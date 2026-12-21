/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-12-20
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

static const char* LOG_TAG __attribute__((unused)) = "BeeperClass";

#include "esp_err.h"

#include "print_uart/print_uart.h"
#include "beeper.h"


BeeperClass::BeeperClass()
    : _config(),
      _offTimer(nullptr),
      _mutex(xSemaphoreCreateRecursiveMutex()),
      _duty(0),
      _offDeadlineUs(0),
      _ready(false)
{
}


void BeeperClass::_lock()
{
    if (_mutex != nullptr)
    {
        xSemaphoreTakeRecursive(_mutex, portMAX_DELAY);
    }
}


void BeeperClass::_unlock()
{
    if (_mutex != nullptr)
    {
        xSemaphoreGiveRecursive(_mutex);
    }
}


void BeeperClass::_writeDuty(uint32_t duty)
{
    ledc_set_duty(_config.speedMode, _config.channel, duty);
    ledc_update_duty(_config.speedMode, _config.channel);
}


void BeeperClass::_offCallback(void* arg)
{
    BeeperClass* self = static_cast<BeeperClass*>(arg);

    self->_lock();

    // Si mientras tanto se ha lanzado otro tono, su deadline es posterior
    if (self->_ready && esp_timer_get_time() >= self->_offDeadlineUs)
    {
        self->_offDeadlineUs = 0;
        self->_writeDuty(0);
    }

    self->_unlock();
}


void BeeperClass::setup(const BeeperConfig& config)
{
    _lock();

    _config = config;
    _duty = (1u << (uint8_t)_config.dutyResolution) / 2;

    ledc_timer_config_t timerConf = {};
    timerConf.speed_mode = _config.speedMode;
    timerConf.duty_resolution = _config.dutyResolution;
    timerConf.timer_num = _config.timerNum;
    timerConf.freq_hz = 2000;
    timerConf.clk_cfg = LEDC_AUTO_CLK;

    esp_err_t err = ledc_timer_config(&timerConf);
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "error configurando timer LEDC: %s", esp_err_to_name(err));
        _unlock();
        return;
    }

    ledc_channel_config_t channelConf = {};
    channelConf.gpio_num = (int)_config.pin;
    channelConf.speed_mode = _config.speedMode;
    channelConf.channel = _config.channel;
    channelConf.timer_sel = _config.timerNum;
    channelConf.duty = 0;
    channelConf.hpoint = 0;

    err = ledc_channel_config(&channelConf);
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "error configurando canal LEDC: %s", esp_err_to_name(err));
        _unlock();
        return;
    }

    if (_offTimer == nullptr)
    {
        esp_timer_create_args_t args = {};
        args.callback = &BeeperClass::_offCallback;
        args.arg = this;
        args.dispatch_method = ESP_TIMER_TASK;
        args.name = "beeper";

        err = esp_timer_create(&args, &_offTimer);
        if (err != ESP_OK)
        {
            printUartE(LOG_TAG, "error creando timer de corte: %s", esp_err_to_name(err));
            _unlock();
            return;
        }
    }

    _ready = true;

    printUartI(LOG_TAG, "zumbador listo: GPIO%d", _config.pin);

    _unlock();
}


void BeeperClass::tone(uint16_t freqHz, uint16_t durationMs)
{
    if (freqHz == 0 || durationMs == 0)
    {
        return;
    }

    _lock();

    if (!_ready)
    {
        _unlock();
        return;
    }

    esp_err_t err = ledc_set_freq(_config.speedMode, _config.timerNum, freqHz);
    if (err == ESP_OK)
    {
        err = ledc_set_duty(_config.speedMode, _config.channel, _duty);
    }
    if (err == ESP_OK)
    {
        err = ledc_update_duty(_config.speedMode, _config.channel);
    }
    if (err == ESP_OK)
    {
        _offDeadlineUs = esp_timer_get_time() + (int64_t)durationMs * 1000;
        esp_timer_stop(_offTimer);
        esp_timer_start_once(_offTimer, (uint64_t)durationMs * 1000);
    }
    else
    {
        printUartE(LOG_TAG, "error emitiendo tono: %s", esp_err_to_name(err));
    }

    _unlock();
}


void BeeperClass::off()
{
    _lock();

    if (!_ready)
    {
        _unlock();
        return;
    }

    _offDeadlineUs = 0;
    esp_timer_stop(_offTimer);
    _writeDuty(0);

    _unlock();
}
