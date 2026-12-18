#include "i2s_port.h"
#include "config.h"

bool initI2s(i2s_chan_handle_t &channel, bool input) {
    if (channel) return true;
    i2s_chan_config_t bus = I2S_CHANNEL_DEFAULT_CONFIG(
        input ? I2S_NUM_0 : I2S_NUM_1, I2S_ROLE_MASTER);
    bus.dma_desc_num = 4;
    bus.dma_frame_num = 128;
    bus.auto_clear_after_cb = !input;
    if (i2s_new_channel(&bus, input ? nullptr : &channel, input ? &channel : nullptr) != ESP_OK)
        return false;
    i2s_std_config_t conf{};
    conf.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(input ? MICROPHONE_SAMPLE_RATE : SPEAKER_SAMPLE_RATE);
    const auto width = input ? I2S_DATA_BIT_WIDTH_32BIT : I2S_DATA_BIT_WIDTH_16BIT;
    conf.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(width, I2S_SLOT_MODE_STEREO);
    conf.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    conf.gpio_cfg.bclk = gpio_num_t(input ? MIC_BCLK : AMP_BCLK);
    conf.gpio_cfg.ws = gpio_num_t(input ? MIC_WS : AMP_WS);
    conf.gpio_cfg.din = input ? gpio_num_t(MIC_DATA) : I2S_GPIO_UNUSED;
    conf.gpio_cfg.dout = input ? I2S_GPIO_UNUSED : gpio_num_t(AMP_DATA);
    if (i2s_channel_init_std_mode(channel, &conf) == ESP_OK) return true;
    i2s_del_channel(channel);
    channel = nullptr;
    return false;
}
