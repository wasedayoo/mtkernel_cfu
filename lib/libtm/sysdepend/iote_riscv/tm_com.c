#include <tk/tkernel.h>

#if USE_TMONITOR
#include "../../libtm.h"

#if defined(CFU_CONSOLE_LCD)
#include "st7789.h"
#elif defined(CFU_CONSOLE_TOHOST)
#define TOHOST_ADDR		((volatile UW *)0x80000000U)
#else
#define UART0_THR		((volatile UW *)0x80000000U)
#define UART0_LSR		((volatile UW *)0x80000004U)
#define UART0_TX_READY		0x00000001U
#endif

EXPORT	void	tm_snd_dat( const UB* buf, INT size )
{
	INT i;
	for (i = 0; i < size; i++) {
#if defined(CFU_CONSOLE_LCD)
		/* libtm inserts CR before LF; the LCD advances on LF. */
		if (buf[i] != '\r') {
			char glyph[] = { buf[i] < 128 ? (char)buf[i] : '?', 0 };
			pg_lcd_prints(glyph);
		}
#elif defined(CFU_CONSOLE_TOHOST)
		*TOHOST_ADDR = buf[i];
#else
		/* Wait for transmitter ready (bit 0) */
		while ((*UART0_LSR & UART0_TX_READY) == 0U);
		*UART0_THR = buf[i];
#endif
	}
}

EXPORT	void	tm_rcv_dat( UB* buf, INT size )
{
	/* Stub receive */
}

EXPORT	void	tm_com_init(void)
{
	/* No init needed for default UART */
}

#endif /* USE_TMONITOR */
