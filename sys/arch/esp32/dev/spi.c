/*
 * SPI driver for ESP32.
 */
#include <sys/param.h>
#include <sys/config.h>

static int
spi_probe(struct conf_ctlr *config)
{
	return (1);
}

struct driver spidriver = {
	"spi", spi_probe,
};
