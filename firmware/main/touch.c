/* XPT2046 touch controller, polled. Pressure decides touched or not, so the
 * interrupt pin is not used. */
#include "touch.h"
#include "board.h"
#include "driver/spi_master.h"
#include "esp_err.h"

static spi_device_handle_t s_dev;

/* One conversion: command byte out, 12 bits back. */
static int xfer(uint8_t cmd)
{
    spi_transaction_t t = {
        .length = 24,
        .flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA,
        .tx_data = {cmd, 0, 0, 0},
    };
    if (spi_device_polling_transmit(s_dev, &t) != ESP_OK) return 0;
    return (((int)t.rx_data[1] << 8) | t.rx_data[2]) >> 3 & 0xFFF;
}

void touch_init(void)
{
    const spi_device_interface_config_t dev = {
        .clock_speed_hz = TOUCH_SPI_HZ, .mode = 0,
        .spics_io_num = TOUCH_PIN_CS, .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(LCD_SPI_HOST, &dev, &s_dev));
    xfer(0x90);     /* leaves the controller powered down between readings */
}

int touch_raw(int *rx, int *ry, int *z)
{
    int z1 = xfer(0xB1), z2 = xfer(0xC1);
    int pressure = z1 + 4095 - z2;
    *z = pressure;
    if (pressure < TOUCH_Z_MIN) {
        xfer(0x90);
        return 0;
    }
    xfer(0x91);     /* first reading after the switch-over is discarded */
    int a[3], b[3];
    for (int i = 0; i < 3; ++i) {
        a[i] = xfer(0x91);
        b[i] = xfer(0xD1);
    }
    xfer(0x90);
    int amin = a[0], amax = a[0], bmin = b[0], bmax = b[0];
    for (int i = 1; i < 3; ++i) {
        if (a[i] < amin) amin = a[i];
        if (a[i] > amax) amax = a[i];
        if (b[i] < bmin) bmin = b[i];
        if (b[i] > bmax) bmax = b[i];
    }
    if (amax - amin > TOUCH_JITTER_MAX || bmax - bmin > TOUCH_JITTER_MAX) return 1;
    *rx = (a[0] + a[1] + a[2]) / 3;
    *ry = (b[0] + b[1] + b[2]) / 3;
    return 2;
}
