#include "atmega324.h"
#include "st7789.h"

int main(void) {
	st7789_enable(dev(),dev()->spi,NULL);

	while(1);
}
