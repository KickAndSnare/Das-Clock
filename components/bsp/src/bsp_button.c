// components/bsp/src/bsp_button.c
// 移植自 trae_card/components/platform/platform_esp32/src/btn_BSP.c
#include "bsp_button.h"
#include "bsp_pins.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include "freertos/task.h"

static const char *TAG = "bsp_btn";

static const uint16_t BTN_MV[BSP_BTN_COUNT][2] = BSP_BTN_MV_TABLE;

static esp_timer_handle_t poll_timer;
static bsp_btn_cb_t    s_cb;
static void           *s_user;
static volatile bool   s_ready;

// ADC1 是 unit 级独占资源:BSP 与 bsp_button_read_mv() 必须共用同一个 oneshot
// 句柄。谁第二个调 adc_oneshot_new_unit() 谁就拿到 "adc1 is already in use"。
static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t         s_cali;

#define BSP_BTN_ATTEN  ADC_ATTEN_DB_12       // 量程约 0~3100mV,覆盖松开态

// Key lock (see BSP_BTN_CONFIRM_MS / BSP_BTN_HOLD_MS in bsp_pins.h). The ladder can
// report only one key at a time, so the three drivers share one decoded key instead
// of judging their own window independently. -1 means no key.
typedef struct {
    int locked;          // key currently reported as pressed, or -1
    int candidate;       // differing window being timed, or -1 when none is pending
    int64_t since_us;    // when the candidate window was first seen
    bool pending;        // a candidate is being timed
} bsp_btn_decoder_t;
static bsp_btn_decoder_t s_decoder = { .locked = -1, .candidate = -1 };
static volatile uint32_t s_glitches;

// Half-open windows prevent two keys from matching a shared boundary.
static int window_of(int mv) {
    if (mv < 0) return -1;   // read/conversion failure is never a key
    for (int i = 0; i < BSP_BTN_COUNT; ++i) {
        if (mv >= BTN_MV[i][0] && mv < BTN_MV[i][1]) return i;
    }
    return -1;
}

static void decoder_reset(bsp_btn_decoder_t *d) {
    *d = (bsp_btn_decoder_t){ .locked = -1, .candidate = -1 };
}

// Feed one sample's window; returns the decoded key. Pure logic for host tests.
static int decoder_feed(bsp_btn_decoder_t *d, int window, int64_t now_us) {
    if (window == d->locked) {
        // A different reading that did not last was a contact glitch: absorbed.
        if (d->pending && d->locked >= 0) ++s_glitches;
        d->pending = false;
        d->candidate = -1;
        return d->locked;
    }
    if (!d->pending || window != d->candidate) {
        d->pending = true;
        d->candidate = window;
        d->since_us = now_us;
    }
    const int64_t need_us = (int64_t)(d->locked < 0 ? BSP_BTN_CONFIRM_MS : BSP_BTN_HOLD_MS) * 1000;
    if (now_us - d->since_us >= need_us) {
        d->locked = d->candidate;
        d->pending = false;
        d->candidate = -1;
    }
    return d->locked;
}

static int64_t down_since;
static bool held;
static volatile int stable_key=-1;
bool bsp_button_still_down(bsp_btn_t key){return stable_key==(int)key;}
static void feed_key(int mv, int64_t now){
    int old=s_decoder.locked;
    int key=decoder_feed(&s_decoder,window_of(mv),now);
    stable_key=s_decoder.pending?-1:key;
    if(key!=old){
        if(old>=0 && s_cb) s_cb((bsp_btn_t)old,BSP_BTN_RELEASE,s_user);
        down_since=now;
        held=false;
        if(key>=0 && s_cb) s_cb((bsp_btn_t)key,BSP_BTN_PRESS,s_user);
    }else if(key>=0 && !held && !s_decoder.pending &&
             now-down_since>=BSP_BTN_LONG_PRESS_MS*1000LL){
        held=true;
        if(s_cb) s_cb((bsp_btn_t)key,BSP_BTN_LONG,s_user);
    }
}
static void sample_keys(void *arg){
    if(!s_ready) return;
    int total=0;
    for(int i=0;i<3;i++){
        int sample=bsp_button_read_mv();
        if(sample<0){feed_key(-1,esp_timer_get_time());return;}
        total+=sample;
    }
    feed_key(total/3,esp_timer_get_time());
}
static esp_err_t button_cleanup(void){
    s_ready=false;
    if(poll_timer){
        esp_timer_stop(poll_timer);
        esp_err_t e=esp_timer_delete(poll_timer);
        if(e!=ESP_OK) return e;
        poll_timer=NULL;
    }
    if(s_cali){
        esp_err_t e=adc_cali_delete_scheme_curve_fitting(s_cali);
        if(e!=ESP_OK) return e;
        s_cali=NULL;
    }
    if(s_adc){
        esp_err_t e=adc_oneshot_del_unit(s_adc);
        if(e!=ESP_OK) return e;
        s_adc=NULL;
    }
    return ESP_OK;
}
esp_err_t bsp_button_init(bsp_btn_cb_t cb, void *user) {
    if (s_ready) {
        s_cb = cb;
        s_user = user;
        return ESP_OK;
    }
    if (s_adc || s_cali) {
        ESP_LOGE(TAG, "上次按键初始化回滚不完整，拒绝覆盖仍存活的 ADC 句柄");
        return ESP_ERR_INVALID_STATE;
    }
    s_cb = cb; s_user = user;

    // BSP owns one ADC unit and one calibration handle for polling and reads.
    const adc_oneshot_unit_init_cfg_t ucfg = { .unit_id = BSP_BTN_ADC_UNIT };
    esp_err_t ae = adc_oneshot_new_unit(&ucfg, &s_adc);
    if (ae != ESP_OK) {
        ESP_LOGE(TAG, "ADC unit 创建失败 (%s)", esp_err_to_name(ae));
        s_adc = NULL;
        (void)button_cleanup();
        return ae;
    }

    const adc_oneshot_chan_cfg_t channel = {
        .atten = BSP_BTN_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ae = adc_oneshot_config_channel(s_adc, BSP_BTN_ADC_CHANNEL, &channel);
    if (ae != ESP_OK) { (void)button_cleanup(); return ae; }
    const adc_cali_curve_fitting_config_t cal = {
        .unit_id = BSP_BTN_ADC_UNIT,
        .chan = BSP_BTN_ADC_CHANNEL,
        .atten = BSP_BTN_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ae = adc_cali_create_scheme_curve_fitting(&cal, &s_cali);
    if (ae != ESP_OK) {
        ESP_LOGE(TAG, "ADC 校准创建失败: %s", esp_err_to_name(ae));
        (void)button_cleanup();
        return ae; // No guessed mV: an unavailable reading is not an UP press.
    }

    decoder_reset(&s_decoder);
    const esp_timer_create_args_t timer_args={
        .callback=sample_keys,.name="keys",.skip_unhandled_events=true
    };
    ae=esp_timer_create(&timer_args,&poll_timer);
    if(ae==ESP_OK) ae=esp_timer_start_periodic(poll_timer,5000);
    if(ae!=ESP_OK){button_cleanup();return ae;}
    s_ready=true;
    ESP_LOGI(TAG,"keys ready: 5ms scan, %d/%dms debounce, %dms hold",
        BSP_BTN_CONFIRM_MS,BSP_BTN_HOLD_MS,BSP_BTN_LONG_PRESS_MS);
    return ESP_OK;
}

uint32_t bsp_button_glitch_count(void) {
    return s_glitches;
}

int bsp_button_read_mv(void) {
    // 读的是 bsp_button_init() 建好、并与 BSP 共用的那一路 ADC。
    // 单次采样与组件的按键轮询互不干扰(oneshot 内部自带锁)。
    if (!s_adc || !s_cali) return -1;

    int raw = 0, mv = 0;
    if (adc_oneshot_read(s_adc, BSP_BTN_ADC_CHANNEL, &raw) != ESP_OK) return -1;
    if (adc_cali_raw_to_voltage(s_cali, raw, &mv) != ESP_OK) return -1;
    return mv;
}

esp_err_t bsp_button_prepare_deep_sleep(int *level) {
    if (level) *level = 0;

    // ① 先停按键驱动,再放 ADC —— 反过来会让 timer 回调碰到已释放的句柄。
    // 回滚不完整时(仍有存活的按键句柄或 ADC unit)不能切回数字输入:否则
    // 既留下仍会轮询的驱动,又让调用方误以为可以安全入睡。
    esp_err_t err = button_cleanup();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "按键/ADC 回滚不完整,拒绝切回数字输入: %s", esp_err_to_name(err));
        return err;
    }

    // ② 按键脚交回普通数字输入 + 上拉(与板上 10k 外部上拉并联)。
    const gpio_num_t pin = (gpio_num_t)BSP_BTN_GPIO;
    err = gpio_set_direction(pin, GPIO_MODE_INPUT);
    if (err == ESP_OK) err = gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "按键脚切回数字输入失败: %s", esp_err_to_name(err));
        return err;
    }

    // 上拉建立需要一点时间,再回读。
    vTaskDelay(pdMS_TO_TICKS(20));
    if (level) *level = gpio_get_level(pin);
    ESP_LOGI(TAG, "按键已释放,深睡唤醒脚 GPIO%d 电平=%d", (int)pin, level ? *level : -1);
    return ESP_OK;
}
