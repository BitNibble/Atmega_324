/********************************************************************
	ATMEGA 1284P REGISTER
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 1284P (Compatible with 1284/1284P)
Date:     12122026
********************************************************************/
#ifndef _ATMEGA1284P_REGISTER_H_
	#define _ATMEGA1284P_REGISTER_H_

/*** Library ***/
#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>

/*** Base Typedef ***/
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

/*****************************/
/*****     REGISTER       ****/
/*****************************/
// PINA 0x20 (U_byte)
// DDRA 0x21 (U_byte)
// PORTA 0x22 (U_byte)
// PINB 0x23 (U_byte)
// DDRB 0x24 (U_byte)
// PORTB 0x25 (U_byte)
// PINC 0x26 (U_byte)
// DDRC 0x27 (U_byte)
// PORTC 0x28 (U_byte)
// PIND 0x29 (U_byte)
// DDRD 0x2A (U_byte)
// PORTD 0x2B (U_byte)
// Reserved 0x2C - 0x34
typedef union {
	struct{
		uint8_t tov0 : 1, ocf0a : 1, ocf0b : 1, fill0 : 5;
	}par;
	uint8_t var;
} TIFR0_TypeDef; // 0x35
typedef union {
	struct{
		uint8_t tov1 : 1, ocf1a : 1, ocf1b : 1, fill0 : 2, icf1 : 1, fill1 : 2;
	}par;
	uint8_t var;
} TIFR1_TypeDef; // 0x36
typedef union {
	struct{
		uint8_t tov2 : 1, ocf2a : 1, ocf2b : 1, fill0 : 5;
	}par;
	uint8_t var;
} TIFR2_TypeDef; // 0x37
typedef union {
	struct{
		uint8_t tov3 : 1, ocf3a : 1, ocf3b : 1, fill0 : 2, icf3 : 1, fill1 : 2;
	}par;
	uint8_t var;
} TIFR3_TypeDef; // 0x38
// Reserved 0x39 - 0x3A
typedef union {
	struct{
		uint8_t pcif0 : 1, pcif1 : 1, pcif2 : 1, pcif3 : 1, fill0 : 4;
	}par;
	uint8_t var;
} PCIFR_TypeDef; // 0x3B
typedef union {
	struct{
		uint8_t intf0 : 1, intf1 : 1, intf2 : 1, fill0 : 5;
	}par;
	uint8_t var;
} EIFR_TypeDef; // 0x3C
typedef union {
	struct{
		uint8_t int0 : 1, int1 : 1, int2 : 1, fill0 : 5;
	}par;
	uint8_t var;
} EIMSK_TypeDef; // 0x3D
// GPIOR0 0x3E (U_byte)
typedef union {
	struct{
		uint8_t eere : 1, eepe : 1, eempe : 1, eerie : 1, eepm : 2, fill0 : 2;
	}par;
	uint8_t var;
} EECR_TypeDef; // 0x3F
// EEDR 0x40 (U_byte)
// EEARL EEARH 0x41 0x42 (U_dbyte)
typedef union {
	struct{
		uint8_t psrsync : 1, psrasy : 1, fill0 : 5, tsm : 1;
	}par;
	uint8_t var;
} GTCCR_TypeDef; // 0x43
typedef union {
	struct{
		uint8_t wgm00 : 1, wgm01 : 1, fill0 : 2, com0b : 2, com0a : 2;
	}par;
	uint8_t var;
} TCCR0A_TypeDef; // 0x44
typedef union {
	struct{
		uint8_t cs0 : 3, wgm02 : 1, fill0 : 2, foc0b : 1, foc0a : 1;
	}par;
	uint8_t var;
} TCCR0B_TypeDef; // 0x45
// TCNT0 0x46 (U_byte)
// OCR0A 0x47 (U_byte)
// OCR0B 0x48 (U_byte)
// Reserved 0x49
// GPIOR1 0x4A (U_byte)
// GPIOR2 0x4B (U_byte)
typedef union {
	struct{
		uint8_t spr : 2, cpha : 1, cpol : 1, mstr : 1, dord : 1, spe : 1, spie : 1;
	}par;
	uint8_t var;
} SPCR_TypeDef; // 0x4C
typedef union {
	struct{
		uint8_t spi2x : 1, fill0 : 5, wcol : 1, spif : 1;
	}par;
	uint8_t var;
} SPSR_TypeDef; // 0x4D
// SPDR 0x4E (U_byte)
// Reserved 0x4F
typedef union {
	struct{
		uint8_t acis : 2, acic : 1, acie : 1, aci : 1, aco : 1, acbg : 1, acd : 1;
	}par;
	uint8_t var;
} ACSR_TypeDef; // 0x50
// OCDR 0x51 (U_byte)
// Reserved 0x52
typedef union {
	struct{
		uint8_t se : 1, sm0 : 1, sm1 : 1, sm2 : 1, fill0 : 4;
	}par;
	uint8_t var;
} SMCR_TypeDef; // 0x53
typedef union {
	struct{
		uint8_t porf : 1, extrf : 1, borf : 1, wdrf : 1, jtrf : 1, fill0 : 3;
	}par;
	uint8_t var;
} MCUSR_TypeDef; // 0x54
typedef union {
	struct{
		uint8_t ivce : 1, ivsel : 1, fill0 : 2, pud : 1, bodse : 1, bods : 1, jtd : 1;
	}par;
	uint8_t var;
} MCUCR_TypeDef; // 0x55
// Reserved 0x56
typedef union {
	struct{
		uint8_t spmen : 1, pgers : 1, pgwrt : 1, blbset : 1, rwwsre : 1, sigrd : 1, rwwsb : 1, spmie : 1;
	}par;
	uint8_t var;
} SPMCSR_TypeDef; // 0x57
// Reserved 0x58 - 0x5A
typedef union {
	struct{
		uint8_t rampz0 : 1, fill0 : 7;
	}par;
	uint8_t var;
} RAMPZ_TypeDef; // 0x5B
// Reserved 0x5C
// SPL SPH 0x5D 0x5E (U_dbyte)
typedef union {
	struct{
		uint8_t c : 1, z : 1, n : 1, v : 1, s : 1, h : 1, t : 1, i : 1;
	}par;
	uint8_t var;
} SREG_TypeDef; // 0x5F
typedef union {
	struct{
		uint8_t wdp0 : 1, wdp1 : 1, wdp2 : 1, wde : 1, wdce : 1, wdp3 : 1, wdie : 1, wdif : 1;
	}par;
	uint8_t var;
} WDTCSR_TypeDef; // 0x60
typedef union {
	struct{
		uint8_t clkps : 4, fill0 : 3, clkpce : 1;
	}par;
	uint8_t var;
} CLKPR_TypeDef; // 0x61
// Reserved 0x62 - 0x63
typedef union {
	struct{
		uint8_t pradc : 1, prusart0 : 1, prspi : 1, prtim1 : 1, prusart1 : 1, prtim0 : 1, prtim2 : 1, prtwi : 1;
	}par;
	uint8_t var;
} PRR0_TypeDef; // 0x64
typedef union {
	struct{
		uint8_t prtim3 : 1, fill0 : 7;
	}par;
	uint8_t var;
} PRR1_TypeDef; // 0x65
// OSCCAL 0x66 (U_byte)
// Reserved 0x67
typedef union {
	struct{
		uint8_t pcie0 : 1, pcie1 : 1, pcie2 : 1, pcie3 : 1, fill0 : 4;
	}par;
	uint8_t var;
} PCICR_TypeDef; // 0x68
typedef union {
	struct{
		uint8_t isc0 : 2, isc1 : 2, isc2 : 2, fill0 : 2;
	}par;
	uint8_t var;
} EICRA_TypeDef; // 0x69
// Reserved 0x6A
// PCMSK0 0x6B (U_byte)
// PCMSK1 0x6C (U_byte)
// PCMSK2 0x6D (U_byte)
typedef union {
	struct{
		uint8_t toie0 : 1, ocie0a : 1, ocie0b : 1, fill0 : 5;
	}par;
	uint8_t var;
} TIMSK0_TypeDef; // 0x6E
typedef union {
	struct{
		uint8_t toie1 : 1, ocie1a : 1, ocie1b : 1, fill0 : 2, icie1 : 1, fill1 : 2;
	}par;
	uint8_t var;
} TIMSK1_TypeDef; // 0x6F
typedef union {
	struct{
		uint8_t toie2 : 1, ocie2a : 1, ocie2b : 1, fill0 : 5;
	}par;
	uint8_t var;
} TIMSK2_TypeDef; // 0x70
typedef union {
	struct{
		uint8_t toie3 : 1, ocie3a : 1, ocie3b : 1, fill0 : 2, icie3 : 1, fill1 : 2;
	}par;
	uint8_t var;
} TIMSK3_TypeDef; // 0x71
// Reserved 0x72
// PCMSK3 0x73 (U_byte)
// Reserved 0x74 - 0x77
// ADCL ADCH 0x78 0x79 (U_dbyte)
typedef union {
	struct{
		uint8_t adps : 3, adie : 1, adif : 1, adate : 1, adsc : 1, aden : 1;
	}par;
	uint8_t var;
} ADCSRA_TypeDef; // 0x7A
typedef union {
	struct{
		uint8_t adts : 3, fill0 : 3, acme : 1, fill1 : 1;
	}par;
	uint8_t var;
} ADCSRB_TypeDef; // 0x7B
typedef union {
	struct{
		uint8_t mux : 5, adlar : 1, refs : 2;
	}par;
	uint8_t var;
} ADMUX_TypeDef; // 0x7C
// Reserved 0x7D
typedef union {
	struct{
		uint8_t adc0d : 1, adc1d : 1, adc2d : 1, adc3d : 1, adc4d : 1, adc5d : 1, adc6d : 1, adc7d : 1;
	}par;
	uint8_t var;
} DIDR0_TypeDef; // 0x7E
typedef union {
	struct{
		uint8_t ain0d : 1, ain1d : 1, fill0 : 6;
	}par;
	uint8_t var;
} DIDR1_TypeDef; // 0x7F
typedef union {
	struct{
		uint8_t wgm10 : 1, wgm11 : 1, fill0 : 2, com1b : 2, com1a : 2;
	}par;
	uint8_t var;
} TCCR1A_TypeDef; // 0x80
typedef union {
	struct{
		uint8_t cs1 : 3, wgm12 : 1, wgm13 : 1, fill0 : 1, ices1 : 1, icnc1 : 1;
	}par;
	uint8_t var;
} TCCR1B_TypeDef; // 0x81
typedef union {
	struct{
		uint8_t fill0 : 6, foc1b : 1, foc1a : 1;
	}par;
	uint8_t var;
} TCCR1C_TypeDef; // 0x82
// Reserved 0x83
// TCNT1L TCNT1H 0x84 0x85 (U_dbyte)
// ICR1L ICR1H 0x86 0x87 (U_dbyte)
// OCR1AL OCR1AH 0x88 0x89 (U_dbyte)
// OCR1BL OCR1BH 0x8A 0x8B (U_dbyte)
// Reserved 0x8C - 0x8F
typedef union {
	struct{
		uint8_t wgm30 : 1, wgm31 : 1, fill0 : 2, com3b : 2, com3a : 2;
	}par;
	uint8_t var;
} TCCR3A_TypeDef; // 0x90
typedef union {
	struct{
		uint8_t cs3 : 3, wgm32 : 1, wgm33 : 1, fill0 : 1, ices3 : 1, icnc3 : 1;
	}par;
	uint8_t var;
} TCCR3B_TypeDef; // 0x91
typedef union {
	struct{
		uint8_t fill0 : 6, foc3b : 1, foc3a : 1;
	}par;
	uint8_t var;
} TCCR3C_TypeDef; // 0x92
// Reserved 0x93
// TCNT3L TCNT3H 0x94 0x95 (U_dbyte)
// ICR3L ICR3H 0x96 0x97 (U_dbyte)
// OCR3AL OCR3AH 0x98 0x99 (U_dbyte)
// OCR3BL OCR3BH 0x9A 0x9B (U_dbyte)
// Reserved 0x9C - 0xAF
typedef union {
	struct{
		uint8_t wgm20 : 1, wgm21 : 1, fill0 : 2, com2b : 2, com2a : 2;
	}par;
	uint8_t var;
} TCCR2A_TypeDef; // 0xB0
typedef union {
	struct{
		uint8_t cs2 : 3, wgm22 : 1, fill0 : 2, foc2b : 1, foc2a : 1;
	}par;
	uint8_t var;
} TCCR2B_TypeDef; // 0xB1
// TCNT2 0xB2 (U_byte)
// OCR2A 0xB3 (U_byte)
// OCR2B 0xB4 (U_byte)
// Reserved 0xB5
typedef union {
	struct{
		uint8_t tcr2bub : 1, tcr2aub : 1, ocr2bub : 1, ocr2aub : 1, tcn2ub : 1, as2 : 1, exclk : 1, fill0 : 1;
	}par;
	uint8_t var;
} ASSR_TypeDef; // 0xB6
// Reserved 0xB7
// TWBR 0xB8 (U_byte)
typedef union {
	struct{
		uint8_t twps : 2, fill0 : 1, tws : 5;
	}par;
	uint8_t var;
} TWSR_TypeDef; // 0xB9
typedef union {
	struct{
		uint8_t twgce : 1, twa : 7;
	}par;
	uint8_t var;
} TWAR_TypeDef; // 0xBA
// TWDR 0xBB (U_byte)
typedef union {
	struct{
		uint8_t twie : 1, fill0 : 1, twen : 1, twwc : 1, twsto : 1, twsta : 1, twea : 1, twint : 1;
	}par;
	uint8_t var;
} TWCR_TypeDef; // 0xBC
typedef union {
	struct{
		uint8_t fill0 : 1, twam : 7;
	}par;
	uint8_t var;
} TWAMR_TypeDef; // 0xBD
// Reserved 0xBE - 0xBF
typedef union {
	struct{
		uint8_t mpcm0 : 1, u2x0 : 1, upe0 : 1, dor0 : 1, fe0 : 1, udre0 : 1, txc0 : 1, rxc0 : 1;
	}par;
	uint8_t var;
} UCSR0A_TypeDef; // 0xC0
typedef union {
	struct{
		uint8_t txb80 : 1, rxb80 : 1, ucsz02 : 1, txen0 : 1, rxen0 : 1, udrie0 : 1, txcie0 : 1, rxcie0 : 1;
	}par;
	uint8_t var;
} UCSR0B_TypeDef; // 0xC1
typedef union {
	struct{
		uint8_t ucpol0 : 1, ucsz00 : 1, ucsz01 : 1, usbs0 : 1, upm0 : 2, umsel0 : 2;
	}par;
	uint8_t var;
} UCSR0C_TypeDef; // 0xC2
// Reserved 0xC3
// UBRR0L UBRR0H 0xC4 0xC5 (U_dbyte)
// UDR0 0xC6 (U_byte)
// Reserved 0xC7
typedef union {
	struct{
		uint8_t mpcm1 : 1, u2x1 : 1, upe1 : 1, dor1 : 1, fe1 : 1, udre1 : 1, txc1 : 1, rxc1 : 1;
	}par;
	uint8_t var;
} UCSR1A_TypeDef; // 0xC8
typedef union {
	struct{
		uint8_t txb81 : 1, rxb81 : 1, ucsz12 : 1, txen1 : 1, rxen1 : 1, udrie1 : 1, txcie1 : 1, rxcie1 : 1;
	}par;
	uint8_t var;
} UCSR1B_TypeDef; // 0xC9
typedef union {
	struct{
		uint8_t ucpol1 : 1, ucsz10 : 1, ucsz11 : 1, usbs1 : 1, upm1 : 2, umsel1 : 2;
	}par;
	uint8_t var;
} UCSR1C_TypeDef; // 0xCA
// Reserved 0xCB
// UBRR1L UBRR1H 0xCC 0xCD (U_dbyte)
// UDR1 0xCE (U_byte)
// Reserved 0xCF - 0xFF

#endif
/*** EOF ***/

