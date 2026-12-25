/********************************************************************
ATMEGA 324A REGISTER
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 324A (Compatible with 164A/324A/644A/1284)
Date:     25122026 (commented W1C flags)
********************************************************************/
#ifndef _ATMEGA324A_REGISTER_H_
#define _ATMEGA324A_REGISTER_H_

#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>

typedef union {
	struct {
		uint8_t bit0:1,bit1:1,bit2:1,bit3:1,bit4:1,bit5:1,bit6:1,bit7:1;
	} par;
	uint8_t var;
} U_byte;

typedef union {
	struct{
		uint8_t l;
		uint8_t h;
	}par;
	uint16_t var;
} U_dbyte;

/* W1C (Write-1-to-Clear): tov0, ocf0a, ocf0b clear by writing 1; do NOT use &= ~mask */
typedef union { struct{ uint8_t tov0 : 1, ocf0a : 1, ocf0b : 1, fill0 : 5; }par; uint8_t var; } TIFR0_TypeDef;
/* W1C: tov1, ocf1a, ocf1b, icf1 clear by writing 1 */
typedef union { struct{ uint8_t tov1 : 1, ocf1a : 1, ocf1b : 1, fill0 : 2, icf1 : 1, fill1 : 2; }par; uint8_t var; } TIFR1_TypeDef;
/* W1C: tov2, ocf2a, ocf2b clear by writing 1 */
typedef union { struct{ uint8_t tov2 : 1, ocf2a : 1, ocf2b : 1, fill0 : 5; }par; uint8_t var; } TIFR2_TypeDef;
/* W1C: pcif0..pcif3 clear by writing 1 */
typedef union { struct{ uint8_t pcif0 : 1, pcif1 : 1, pcif2 : 1, pcif3 : 1, fill0 : 4; }par; uint8_t var; } PCIFR_TypeDef;
/* W1C: intf0..intf2 clear by writing 1 */
typedef union { struct{ uint8_t intf0 : 1, intf1 : 1, intf2 : 1, fill0 : 5; }par; uint8_t var; } EIFR_TypeDef;
typedef union { struct{ uint8_t int0 : 1, int1 : 1, int2 : 1, fill0 : 5; }par; uint8_t var; } EIMSK_TypeDef;
typedef union { struct{ uint8_t eere : 1, eepe : 1, eempe : 1, eerie : 1, eepm : 2, fill0 : 2; }par; uint8_t var; } EECR_TypeDef;
typedef union { struct{ uint8_t psrsync : 1, psrasy : 1, fill0 : 5, tsm : 1; }par; uint8_t var; } GTCCR_TypeDef;
typedef union { struct{ uint8_t wgm00 : 1, wgm01 : 1, fill0 : 2, com0b : 2, com0a : 2; }par; uint8_t var; } TCCR0A_TypeDef;
typedef union { struct{ uint8_t cs0 : 3, wgm02 : 1, fill0 : 2, foc0b : 1, foc0a : 1; }par; uint8_t var; } TCCR0B_TypeDef;
typedef union { struct{ uint8_t spr : 2, cpha : 1, cpol : 1, mstr : 1, dord : 1, spe : 1, spie : 1; }par; uint8_t var; } SPCR_TypeDef;
/* W1C flags: wcol, spif clear by writing 1 (after reading SPSR/SPDR per sequence) */
typedef union { struct{ uint8_t spi2x : 1, fill0 : 5, wcol : 1, spif : 1; }par; uint8_t var; } SPSR_TypeDef;
typedef union { struct{ uint8_t acis : 2, acic : 1, acie : 1, aci : 1, aco : 1, acbg : 1, acd : 1; }par; uint8_t var; } ACSR_TypeDef; /* ACI is W1C */
typedef union { struct{ uint8_t se : 1, sm0 : 1, sm1 : 1, sm2 : 1, fill0 : 4; }par; uint8_t var; } SMCR_TypeDef;
/* Reset flags (porf, extrf, borf, wdrf, jtrf) are cleared by writing 0 (not W1C) */
typedef union { struct{ uint8_t porf : 1, extrf : 1, borf : 1, wdrf : 1, jtrf : 1, fill0 : 3; }par; uint8_t var; } MCUSR_TypeDef;
typedef union { struct{ uint8_t ivce : 1, ivsel : 1, fill0 : 2, pud : 1, bodse : 1, bods : 1, jtd : 1; }par; uint8_t var; } MCUCR_TypeDef;
typedef union { struct{ uint8_t spmen : 1, pgers : 1, pgwrt : 1, blbset : 1, rwwsre : 1, sigrd : 1, rwwsb : 1, spmie : 1; }par; uint8_t var; } SPMCSR_TypeDef;
typedef union { struct{ uint8_t c : 1, z : 1, n : 1, v : 1, s : 1, h : 1, t : 1, i : 1; }par; uint8_t var; } SREG_TypeDef;
/* W1C flag: wdif clears by writing 1; WDE/WDCE have timed write sequence */
typedef union { struct{ uint8_t wdp0 : 1, wdp1 : 1, wdp2 : 1, wde : 1, wdce : 1, wdp3 : 1, wdie : 1, wdif : 1; }par; uint8_t var; } WDTCSR_TypeDef;
typedef union { struct{ uint8_t clkps : 4, fill0 : 3, clkpce : 1; }par; uint8_t var; } CLKPR_TypeDef;
typedef union { struct{ uint8_t pradc : 1, prusart0 : 1, prspi : 1, prtim1 : 1, prusart1 : 1, prtim0 : 1, prtim2 : 1, prtwi : 1; }par; uint8_t var; } PRR0_TypeDef;
typedef union { struct{ uint8_t pcie0 : 1, pcie1 : 1, pcie2 : 1, pcie3 : 1, fill0 : 4; }par; uint8_t var; } PCICR_TypeDef;
typedef union { struct{ uint8_t isc0 : 2, isc1 : 2, isc2 : 2, fill0 : 2; }par; uint8_t var; } EICRA_TypeDef;
typedef union { struct{ uint8_t toie0 : 1, ocie0a : 1, ocie0b : 1, fill0 : 5; }par; uint8_t var; } TIMSK0_TypeDef;
typedef union { struct{ uint8_t toie1 : 1, ocie1a : 1, ocie1b : 1, fill0 : 2, icie1 : 1, fill1 : 2; }par; uint8_t var; } TIMSK1_TypeDef;
typedef union { struct{ uint8_t toie2 : 1, ocie2a : 1, ocie2b : 1, fill0 : 5; }par; uint8_t var; } TIMSK2_TypeDef;
typedef union { struct{ uint8_t adps : 3, adie : 1, adif : 1, adate : 1, adsc : 1, aden : 1; }par; uint8_t var; } ADCSRA_TypeDef; /* ADIF is W1C */
typedef union { struct{ uint8_t adts : 3, fill0 : 3, acme : 1, fill1 : 1; }par; uint8_t var; } ADCSRB_TypeDef;
typedef union { struct{ uint8_t mux : 5, adlar : 1, refs : 2; }par; uint8_t var; } ADMUX_TypeDef;
typedef union { struct{ uint8_t adc0d : 1, adc1d : 1, adc2d : 1, adc3d : 1, adc4d : 1, adc5d : 1, adc6d : 1, adc7d : 1; }par; uint8_t var; } DIDR0_TypeDef;
typedef union { struct{ uint8_t ain0d : 1, ain1d : 1, fill0 : 6; }par; uint8_t var; } DIDR1_TypeDef;
typedef union { struct{ uint8_t wgm10 : 1, wgm11 : 1, fill0 : 2, com1b : 2, com1a : 2; }par; uint8_t var; } TCCR1A_TypeDef;
typedef union { struct{ uint8_t cs1 : 3, wgm12 : 1, wgm13 : 1, fill0 : 1, ices1 : 1, icnc1 : 1; }par; uint8_t var; } TCCR1B_TypeDef;
typedef union { struct{ uint8_t fill0 : 6, foc1b : 1, foc1a : 1; }par; uint8_t var; } TCCR1C_TypeDef;
typedef union { struct{ uint8_t wgm20 : 1, wgm21 : 1, fill0 : 2, com2b : 2, com2a : 2; }par; uint8_t var; } TCCR2A_TypeDef;
typedef union { struct{ uint8_t cs2 : 3, wgm22 : 1, fill0 : 2, foc2b : 1, foc2a : 1; }par; uint8_t var; } TCCR2B_TypeDef;
typedef union { struct{ uint8_t tcr2bub : 1, tcr2aub : 1, ocr2bub : 1, ocr2aub : 1, tcn2ub : 1, as2 : 1, exclk : 1, fill0 : 1; }par; uint8_t var; } ASSR_TypeDef;
typedef union { struct{ uint8_t twps : 2, fill0 : 1, tws : 5; }par; uint8_t var; } TWSR_TypeDef;
typedef union { struct{ uint8_t twgce : 1, twa : 7; }par; uint8_t var; } TWAR_TypeDef;
typedef union { struct{ uint8_t twie : 1, fill0 : 1, twen : 1, twwc : 1, twsto : 1, twsta : 1, twea : 1, twint : 1; }par; uint8_t var; } TWCR_TypeDef; /* TWINT is W1C */
typedef union { struct{ uint8_t fill0 : 1, twam : 7; }par; uint8_t var; } TWAMR_TypeDef;
/* UCSR0A / UCSR1A: txc0/txc1 are W1C; rx0/udre0/fe0/dor0/upe0 are read-only status flags */
typedef union { struct{ uint8_t mpcm0 : 1, u2x0 : 1, upe0 : 1, dor0 : 1, fe0 : 1, udre0 : 1, txc0 : 1, rxc0 : 1; }par; uint8_t var; } UCSR0A_TypeDef;
typedef union { struct{ uint8_t txb80 : 1, rxb80 : 1, ucsz02 : 1, txen0 : 1, rxen0 : 1, udrie0 : 1, txcie0 : 1, rxcie0 : 1; }par; uint8_t var; } UCSR0B_TypeDef;
typedef union { struct{ uint8_t ucpol0 : 1, ucsz00 : 1, ucsz01 : 1, usbs0 : 1, upm0 : 2, umsel0 : 2; }par; uint8_t var; } UCSR0C_TypeDef;
typedef union { struct{ uint8_t mpcm1 : 1, u2x1 : 1, upe1 : 1, dor1 : 1, fe1 : 1, udre1 : 1, txc1 : 1, rxc1 : 1; }par; uint8_t var; } UCSR1A_TypeDef;
typedef union { struct{ uint8_t txb81 : 1, rxb81 : 1, ucsz12 : 1, txen1 : 1, rxen1 : 1, udrie1 : 1, txcie1 : 1, rxcie1 : 1; }par; uint8_t var; } UCSR1B_TypeDef;
typedef union { struct{ uint8_t ucpol1 : 1, ucsz10 : 1, ucsz11 : 1, usbs1 : 1, upm1 : 2, umsel1 : 2; }par; uint8_t var; } UCSR1C_TypeDef;

#endif
/*** EOF ***/

