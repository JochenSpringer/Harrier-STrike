| Harrier Strike ST - Systemteil (68000, GNU as, MIT-Syntax)
	.text
	.globl	_start
_start:
	move.l	4(%sp),%a5		| Basepage
	lea	stack_top,%sp
	move.l	12(%a5),%d0
	add.l	20(%a5),%d0
	add.l	28(%a5),%d0
	add.l	#0x100,%d0
	move.l	%d0,-(%sp)
	move.l	%a5,-(%sp)
	clr.w	-(%sp)
	move.w	#0x4a,-(%sp)		| Mshrink
	trap	#1
	lea	12(%sp),%sp
	| BSS loeschen
	move.l	24(%a5),%a0
	move.l	28(%a5),%d0
	lsr.l	#2,%d0
1:	clr.l	(%a0)+
	subq.l	#1,%d0
	bgt.s	1b
	jsr	main
	clr.w	-(%sp)
	trap	#1

| long gemdos_super(long ssp)
	.globl	gemdos_super
gemdos_super:
	move.l	4(%sp),-(%sp)
	move.w	#0x20,-(%sp)
	trap	#1
	addq.l	#6,%sp
	rts

| short xb_getrez(void)
	.globl	xb_getrez
xb_getrez:
	move.w	#4,-(%sp)
	trap	#14
	addq.l	#2,%sp
	rts

| void *xb_physbase(void)
	.globl	xb_physbase
xb_physbase:
	move.w	#2,-(%sp)
	trap	#14
	addq.l	#2,%sp
	move.l	%d0,%a0
	rts
	.globl	xb_logbase
xb_logbase:
	move.w	#3,-(%sp)
	trap	#14
	addq.l	#2,%sp
	move.l	%d0,%a0
	rts

| void xb_setscreen(void *log, void *phys, long rez)
	.globl	xb_setscreen
xb_setscreen:
	move.l	12(%sp),%d0
	move.w	%d0,-(%sp)
	move.l	10(%sp),-(%sp)
	move.l	10(%sp),-(%sp)
	move.w	#5,-(%sp)
	trap	#14
	lea	12(%sp),%sp
	rts

| void xb_vsync(void)
	.globl	xb_vsync
xb_vsync:
	move.w	#37,-(%sp)
	trap	#14
	addq.l	#2,%sp
	rts

| void *linea_font8(void)  -> Zeiger auf 8x8-Fontkopf
	.globl	linea_font8
linea_font8:
	movem.l	%d2/%a2,-(%sp)
	.word	0xa000
	move.l	4(%a1),%d0
	move.l	%d0,%a0
	movem.l	(%sp)+,%d2/%a2
	rts
	.globl	linea_hidemouse
linea_hidemouse:
	movem.l	%d2/%a2,-(%sp)
	.word	0xa00a
	movem.l	(%sp)+,%d2/%a2
	rts
	.globl	linea_showmouse
linea_showmouse:
	movem.l	%d2/%a2,-(%sp)
	.word	0xa000
	move.l	8(%a0),%a1		| INTIN
	clr.w	(%a1)
	.word	0xa009
	movem.l	(%sp)+,%d2/%a2
	rts

| ---------------- Interrupts (nur im Supervisor-Modus aufrufen) -------------
	.globl	hw_install
hw_install:
	move.w	%sr,-(%sp)
	move.w	#0x2700,%sr
	move.l	0x70.w,old_vbl
	move.l	0x118.w,old_acia
	move.l	0x120.w,old_tb
	move.b	0xfffffa07.w,old_iera
	move.b	0xfffffa13.w,old_imra
	move.b	0xfffffa1b.w,old_tbcr
	move.b	0xfffffa21.w,old_tbdr
	move.b	0xfffffa17.w,old_vr
	move.b	0xfffffa19.w,old_tacr
	move.b	0xfffffa1f.w,old_tadr
	move.l	0x110.w,old_td
	move.b	0xfffffa09.w,old_ierb
	move.b	0xfffffa15.w,old_imrb
	move.b	0xfffffa1d.w,old_tcdcr
	move.b	0xfffffa25.w,old_tddr
	bclr	#4,0xfffffa09.w		| Timer D (Sample) erst bei Bedarf an
	move.l	#tdisr,0x110.w
	move.b	0xfffffa1d.w,%d0
	and.b	#0xf0,%d0
	move.b	%d0,0xfffffa1d.w	| Timer D stoppen
	move.b	#125,0xfffffa25.w	| 2457600/4/125 = 4915 Hz
	or.b	#1,%d0
	move.b	%d0,0xfffffa1d.w
	bset	#4,0xfffffa15.w
	clr.b	0xfffffa19.w
	clr.b	0xfffffa1f.w
	move.b	#7,0xfffffa19.w		| Timer A frei laufend, /200
	move.l	#vbl,0x70.w
	move.l	#acia,0x118.w
	move.l	#timerb,0x120.w
	clr.b	0xfffffa1b.w
	bset	#0,0xfffffa07.w
	bset	#0,0xfffffa13.w
	move.w	(%sp)+,%sr
	move.b	#0x12,%d0		| Maus aus
	bsr	ikbd_send
	move.b	#0x14,%d0		| Joystick-Ereignisse
	bsr	ikbd_send
	rts

	.globl	hw_restore
hw_restore:
	move.w	%sr,-(%sp)
	move.w	#0x2700,%sr
	clr.b	0xfffffa1b.w
	clr.b	0xfffffa19.w
	move.b	old_tadr,0xfffffa1f.w
	move.b	old_tacr,0xfffffa19.w
	move.b	old_ierb,0xfffffa09.w
	move.b	old_imrb,0xfffffa15.w
	move.b	old_tcdcr,0xfffffa1d.w
	move.b	old_tddr,0xfffffa25.w
	move.l	old_td,0x110.w
	move.l	old_vbl,0x70.w
	move.l	old_acia,0x118.w
	move.l	old_tb,0x120.w
	move.b	old_iera,0xfffffa07.w
	move.b	old_imra,0xfffffa13.w
	move.b	old_tbdr,0xfffffa21.w
	move.b	old_tbcr,0xfffffa1b.w
	move.b	old_vr,0xfffffa17.w
	move.w	(%sp)+,%sr
	move.b	#0x08,%d0		| Maus relativ
	bsr	ikbd_send
	rts

ikbd_send:
1:	btst	#1,0xfffffc00.w
	beq.s	1b
	move.b	%d0,0xfffffc02.w
	rts

| VBL: Zaehler, Rasterfarben, Sound, dann alte Routine
vbl:
	move.b	0xfffffa1f.w,vbl_ta
	clr.b	0xffff8260.w		| immer niedrige Aufloesung
	addq.l	#1,vbl_count
	clr.b	0xfffffa1b.w
	move.l	%a0,-(%sp)
	lea	raster_tab,%a0
	move.w	(%a0)+,0xffff8240.w
	move.l	%a0,raster_ptr
	move.b	raster_step,0xfffffa21.w
	move.b	#8,0xfffffa1b.w
	move.l	(%sp)+,%a0
	movem.l	%d0-%d2/%a0-%a2,-(%sp)
	jsr	sound_tick
	movem.l	(%sp)+,%d0-%d2/%a0-%a2
	tst.b	vbl_chain
	beq.s	1f
	move.l	old_vbl,-(%sp)
	rts
1:	rte

| Timer D: ein Sample-Wert (Index*8) -> zwei YM-Lautstaerken (Kanal A und B)
tdisr:
	move.l	%a0,-(%sp)
	move.l	%d0,-(%sp)
	move.l	smp_ptr,%a0
	moveq	#0,%d0
	move.b	(%a0),%d0
	bchg	#0,smp_half
	bne.s	2f
	lsr.b	#4,%d0			| oberes Halbbyte zuerst
	bra.s	3f
2:	and.b	#15,%d0
	addq.l	#1,%a0
	move.l	%a0,smp_ptr
3:	lsl.w	#3,%d0
	lea	smp_tab,%a0
	add.w	%d0,%a0
	move.l	(%a0)+,0xffff8800.w
	move.l	(%a0),0xffff8800.w
	subq.w	#1,smp_cnt
	bne.s	1f
	bclr	#4,0xfffffa09.w
1:	move.l	(%sp)+,%d0
	move.l	(%sp)+,%a0
	bclr	#4,0xfffffa11.w
	rte

| void smp_start(const u8 *p, short n, short tddr)
	.globl	smp_start
smp_start:
	move.w	%sr,-(%sp)
	move.w	#0x2700,%sr
	move.l	6(%sp),smp_ptr
	move.w	12(%sp),smp_cnt
	move.b	17(%sp),0xfffffa25.w	| Abspielrate dieses Samples
	clr.b	smp_half
	bset	#4,0xfffffa09.w
	move.w	(%sp)+,%sr
	rts
	.globl	smp_stop
smp_stop:
	bclr	#4,0xfffffa09.w
	clr.w	smp_cnt
	rts

timerb:
	move.l	%a0,-(%sp)
	move.l	raster_ptr,%a0
	move.w	(%a0)+,0xffff8240.w
	move.l	%a0,raster_ptr
	move.l	(%sp)+,%a0
	bclr	#0,0xfffffa0f.w
	rte

| Tastatur-ACIA: Tasten und Joystickpakete
acia:
	movem.l	%d0/%a0,-(%sp)
.La_loop:
	move.b	0xfffffc00.w,%d0
	btst	#7,%d0
	beq	.La_midi
	btst	#0,%d0
	beq	.La_midi
	move.b	0xfffffc02.w,%d0
	tst.b	ik_state
	bne.s	.La_pkt
	cmp.b	#0xf6,%d0
	bcc.s	.La_head
	lea	keytab,%a0
	and.w	#0xff,%d0
	bclr	#7,%d0
	bne.s	.La_up
	st	0(%a0,%d0.w)
	move.b	%d0,last_key
	bra.s	.La_loop
.La_up:	sf	0(%a0,%d0.w)
	bra.s	.La_loop
.La_head:
	cmp.b	#0xfe,%d0
	bne.s	1f
	move.b	#1,ik_state
	bra.s	.La_loop
1:	cmp.b	#0xff,%d0
	bne.s	2f
	move.b	#2,ik_state
	bra.s	.La_loop
2:	cmp.b	#0xf8,%d0
	bcs.s	3f
	cmp.b	#0xfb,%d0
	bhi.s	3f
	move.b	#4,ik_state		| Mauspaket: 2 Byte ueberspringen
	bra.s	.La_loop
3:	move.b	#0,ik_state
	bra	.La_loop
.La_pkt:
	cmp.b	#1,ik_state
	bne.s	1f
	move.b	%d0,joy0
	clr.b	ik_state
	bra	.La_loop
1:	cmp.b	#2,ik_state
	bne.s	2f
	move.b	%d0,joy1
	clr.b	ik_state
	bra	.La_loop
2:	cmp.b	#4,ik_state
	bne.s	3f
	move.b	#5,ik_state
	bra	.La_loop
3:	clr.b	ik_state
	bra	.La_loop
.La_midi:
	move.b	0xfffffc04.w,%d0
	btst	#0,%d0
	beq.s	1f
	move.b	0xfffffc06.w,%d0
1:	bclr	#6,0xfffffa11.w
	movem.l	(%sp)+,%d0/%a0
	rte

| ---------------- Schnelle Grafikroutinen ----------------
| void fast_clear(void *dst, long bytes)  bytes Vielfaches von 160
	.globl	fast_clear
fast_clear:
	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move.l	48(%sp),%a0
	move.l	52(%sp),%d0
	add.l	%d0,%a0
	divu	#160,%d0
	subq.w	#1,%d0
	moveq	#0,%d1
	moveq	#0,%d2
	moveq	#0,%d3
	moveq	#0,%d4
	moveq	#0,%d5
	moveq	#0,%d6
	moveq	#0,%d7
	move.l	%d1,%a1
	move.l	%d1,%a2
	move.l	%d1,%a3
	move.l	%d1,%a4
	move.l	%d1,%a5
	move.l	%d1,%a6
1:	movem.l	%d1-%d7/%a1-%a3,-(%a0)
	movem.l	%d1-%d7/%a1-%a3,-(%a0)
	movem.l	%d1-%d7/%a1-%a3,-(%a0)
	movem.l	%d1-%d7/%a1-%a3,-(%a0)
	dbra	%d0,1b
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts

| void blit_rows(void *dst, void *src, short rows, short srcstride)
| kopiert je Zeile 160 Byte
	.globl	blit_rows
blit_rows:
	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move.l	48(%sp),%a1
	move.l	52(%sp),%a0
	move.w	58(%sp),%d0
	move.w	62(%sp),%a6
	sub.w	#160,%a6
	subq.w	#1,%d0
1:	movem.l	(%a0)+,%d1-%d7/%a2-%a4
	movem.l	%d1-%d7/%a2-%a4,(%a1)
	movem.l	(%a0)+,%d1-%d7/%a2-%a4
	movem.l	%d1-%d7/%a2-%a4,40(%a1)
	movem.l	(%a0)+,%d1-%d7/%a2-%a4
	movem.l	%d1-%d7/%a2-%a4,80(%a1)
	movem.l	(%a0)+,%d1-%d7/%a2-%a4
	movem.l	%d1-%d7/%a2-%a4,120(%a1)
	lea	160(%a1),%a1
	add.w	%a6,%a0
	dbra	%d0,1b
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts

| ---------------- libgcc-Ersatz fuer 68000 ----------------
	.globl	__mulsi3
__mulsi3:
	move.w	4(%sp),%d0
	mulu	10(%sp),%d0
	move.w	6(%sp),%d1
	mulu	8(%sp),%d1
	add.w	%d1,%d0
	swap	%d0
	clr.w	%d0
	move.w	6(%sp),%d1
	mulu	10(%sp),%d1
	add.l	%d1,%d0
	rts

	.globl	__udivsi3
__udivsi3:
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
	bra	udiv32
	.globl	__umodsi3
__umodsi3:
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
	bsr	udiv32
	move.l	%d1,%d0
	rts
	.globl	__divsi3
__divsi3:
	move.l	%d2,-(%sp)
	move.l	8(%sp),%d0
	move.l	12(%sp),%d1
	moveq	#0,%d2
	tst.l	%d0
	bpl.s	1f
	neg.l	%d0
	not.b	%d2
1:	tst.l	%d1
	bpl.s	2f
	neg.l	%d1
	not.b	%d2
2:	bsr	udiv32
	tst.b	%d2
	beq.s	3f
	neg.l	%d0
3:	move.l	(%sp)+,%d2
	rts
	.globl	__modsi3
__modsi3:
	move.l	%d2,-(%sp)
	move.l	8(%sp),%d0
	move.l	12(%sp),%d1
	moveq	#0,%d2
	tst.l	%d0
	bpl.s	1f
	neg.l	%d0
	not.b	%d2
1:	tst.l	%d1
	bpl.s	2f
	neg.l	%d1
2:	bsr	udiv32
	move.l	%d1,%d0
	tst.b	%d2
	beq.s	3f
	neg.l	%d0
3:	move.l	(%sp)+,%d2
	rts
| d0/d1 -> d0 Quotient, d1 Rest (bitweise)
udiv32:
	movem.l	%d2-%d3,-(%sp)
	move.l	%d1,%d2
	moveq	#0,%d1
	moveq	#31,%d3
1:	add.l	%d0,%d0
	addx.l	%d1,%d1
	cmp.l	%d2,%d1
	bcs.s	2f
	sub.l	%d2,%d1
	addq.l	#1,%d0
2:	dbra	%d3,1b
	movem.l	(%sp)+,%d2-%d3
	rts

	.globl	memset
memset:
	move.l	4(%sp),%a0
	move.l	8(%sp),%d1
	move.l	12(%sp),%d0
	bra.s	2f
1:	move.b	%d1,(%a0)+
2:	subq.l	#1,%d0
	bcc.s	1b
	move.l	4(%sp),%d0
	rts
	.globl	memcpy
memcpy:
	move.l	4(%sp),%a0
	move.l	8(%sp),%a1
	move.l	12(%sp),%d0
	bra.s	2f
1:	move.b	(%a1)+,(%a0)+
2:	subq.l	#1,%d0
	bcc.s	1b
	move.l	4(%sp),%d0
	rts

	.data
	.globl	raster_step
raster_step:	.byte	8
	.globl	vbl_chain
vbl_chain:	.byte	1
	.even
	.bss
	.globl	vbl_count, keytab, joy0, joy1, last_key, raster_tab
vbl_count:	.space	4
old_vbl:	.space	4
old_acia:	.space	4
old_tb:		.space	4
raster_ptr:	.space	4
raster_tab:	.space	64
keytab:		.space	128
joy0:		.space	1
joy1:		.space	1
last_key:	.space	1
ik_state:	.space	1
old_iera:	.space	1
old_imra:	.space	1
old_tbcr:	.space	1
old_tbdr:	.space	1
old_vr:		.space	1
old_ierb:	.space	1
old_imrb:	.space	1
old_tcdcr:	.space	1
old_tddr:	.space	1
	.even
old_td:		.space	4
	.globl	smp_ptr, smp_cnt
smp_ptr:	.space	4
smp_cnt:	.space	2
smp_half:	.space	2
old_tacr:	.space	1
old_tadr:	.space	1
	.globl	vbl_ta
vbl_ta:		.space	1
	.even
		.space	8192
stack_top:

| ---------------- Gelaende-Hilfen ----------------
	.equ	RSLOT, 24*8		| Bytes bis zur Kopie im Doppelring
	.equ	RROW, 48*8		| Bytes pro Zeile im Ring
| void sv_shift(const u16 *w, u16 *a, u16 *pa, short sh)
	.text
	.globl	sv_shift
sv_shift:
	movem.l	%d2-%d3/%a2,-(%sp)
	move.l	16(%sp),%a0
	move.l	20(%sp),%a1
	move.l	24(%sp),%a2
	move.w	30(%sp),%d2
	move.w	34(%sp),%d3
	subq.w	#1,%d3
	bmi.s	9f
1:
	.irp	k,0,2,4,6
	moveq	#0,%d0
	move.w	(%a0)+,%d0
	lsl.l	%d2,%d0
	move.w	%d0,\k(%a1)
	move.w	%d0,RSLOT+\k(%a1)
	swap	%d0
	or.w	%d0,\k(%a2)
	or.w	%d0,RSLOT+\k(%a2)
	.endr
	lea	RROW(%a1),%a1
	lea	RROW(%a2),%a2
	dbra	%d3,1b
9:	movem.l	(%sp)+,%d2-%d3/%a2
	rts

| void sv_copy(const u16 *w, u16 *a)
	.globl	sv_copy
sv_copy:
	move.l	4(%sp),%a0
	move.l	8(%sp),%a1
	move.w	14(%sp),%d0
	subq.w	#1,%d0
	bmi.s	9f
1:	move.l	(%a0),(%a1)
	move.l	4(%a0),4(%a1)
	move.l	(%a0)+,RSLOT(%a1)
	move.l	(%a0)+,RSLOT+4(%a1)
	lea	RROW(%a1),%a1
	dbra	%d0,1b
9:	rts

| void c2p_rows(const u8 *colbuf4, u16 *sw, const u32 *tab, short rows)
| colbuf4 enthaelt Farbindex*4, 16 Pixel pro Zeile
	.globl	c2p_rows
c2p_rows:
	movem.l	%d2-%d3/%a2,-(%sp)
	move.l	16(%sp),%a0
	move.l	20(%sp),%a1
	move.l	24(%sp),%a2
	move.w	30(%sp),%d3
	subq.w	#1,%d3
	moveq	#0,%d0
1:	moveq	#0,%d1
	.rept	8
	add.l	%d1,%d1
	move.b	(%a0)+,%d0
	or.l	0(%a2,%d0.w),%d1
	.endr
	moveq	#0,%d2
	.rept	8
	add.l	%d2,%d2
	move.b	(%a0)+,%d0
	or.l	0(%a2,%d0.w),%d2
	.endr
	movep.l	%d1,0(%a1)
	movep.l	%d2,1(%a1)
	addq.l	#8,%a1
	dbra	%d3,1b
	movem.l	(%sp)+,%d2-%d3/%a2
	rts

| void spr_fast(u16 *dst, const u16 *d, short W, short h, short sh, short skip)
| skip: Bytes, die am Ende jeder Quellzeile uebersprungen werden (Clipping)
| Ziel vollstaendig sichtbar (W+1 Woerter breit)
	.globl	spr_fast
spr_fast:
	movem.l	%d2-%d7/%a2,-(%sp)
	move.l	32(%sp),%a1
	move.l	36(%sp),%a0
	move.w	42(%sp),%d5
	move.w	46(%sp),%d6
	move.w	50(%sp),%d7
	subq.w	#1,%d5
	subq.w	#1,%d6
.Lsr:	move.l	%a1,%a2
	move.w	%d5,%d4
.Lsw:	moveq	#0,%d0
	move.w	(%a0)+,%d0
	beq	.Lskip
	swap	%d0
	lsr.l	%d7,%d0
	not.l	%d0
	.irp	k,0,2,4,6
	moveq	#0,%d1
	move.w	(%a0)+,%d1
	swap	%d1
	lsr.l	%d7,%d1
	and.w	%d0,8+\k(%a2)
	or.w	%d1,8+\k(%a2)
	swap	%d0
	swap	%d1
	and.w	%d0,\k(%a2)
	or.w	%d1,\k(%a2)
	swap	%d0
	.endr
	addq.l	#8,%a2
	dbra	%d4,.Lsw
	bra.s	.Lnext
.Lskip:	addq.l	#8,%a0
	addq.l	#8,%a2
	dbra	%d4,.Lsw
.Lnext:	lea	160(%a1),%a1
	add.w	54(%sp),%a0
	dbra	%d6,.Lsr
	movem.l	(%sp)+,%d2-%d7/%a2
	rts

| void spr_mono(u16 *dst, const u16 *d, short W, short h, short sh, short skip)
| einfarbiges Sprite in Farbe 9 (Ebenen 0 und 3), nur die Maske wird geschoben
	.globl	spr_mono
spr_mono:
	movem.l	%d2-%d7/%a2,-(%sp)
	move.l	32(%sp),%a1
	move.l	36(%sp),%a0
	move.w	42(%sp),%d5
	move.w	46(%sp),%d6
	move.w	50(%sp),%d7
	subq.w	#1,%d5
	subq.w	#1,%d6
.Lmr:	move.l	%a1,%a2
	move.w	%d5,%d4
.Lmw:	moveq	#0,%d0
	move.w	(%a0),%d0
	lea	10(%a0),%a0
	beq.s	.Lmskip
	swap	%d0
	lsr.l	%d7,%d0
	move.l	%d0,%d1
	not.l	%d1
	or.w	%d0,8(%a2)
	or.w	%d0,14(%a2)
	and.w	%d1,10(%a2)
	and.w	%d1,12(%a2)
	swap	%d0
	swap	%d1
	or.w	%d0,(%a2)
	or.w	%d0,6(%a2)
	and.w	%d1,2(%a2)
	and.w	%d1,4(%a2)
.Lmskip:	addq.l	#8,%a2
	dbra	%d4,.Lmw
	lea	160(%a1),%a1
	add.w	54(%sp),%a0
	dbra	%d6,.Lmr
	movem.l	(%sp)+,%d2-%d7/%a2
	rts

| void land_fill(u8 *col, const u8 *lut, const u8 *nz, short d, short rows)
| col: Spalte (Schritt 16), lut: Tabelle [17][16], nz: Rauschen (Schritt 128), d: Tiefe der ersten Zeile (>=0)
	.globl	land_fill
land_fill:
	movem.l	%d2-%d3/%a2,-(%sp)
	move.l	16(%sp),%a0
	move.l	20(%sp),%a1
	move.l	24(%sp),%a2
	move.w	30(%sp),%d2
	move.w	34(%sp),%d3
	moveq	#0,%d1
	cmp.w	#16,%d2
	bge.s	3f
	move.w	%d2,%d0
	lsl.w	#4,%d0
	add.w	%d0,%a1
	| Zeilen mit d<16: Tabellenzeiger waechst
1:	subq.w	#1,%d3
	bmi.s	9f
	move.b	(%a2),%d1
	lea	128(%a2),%a2
	move.b	0(%a1,%d1.w),(%a0)
	lea	16(%a1),%a1
	lea	16(%a0),%a0
	addq.w	#1,%d2
	cmp.w	#16,%d2
	blt.s	1b
	bra.s	4f
3:	lea	256(%a1),%a1
4:	subq.w	#1,%d3
	bmi.s	9f
2:	move.b	(%a2),%d1
	lea	128(%a2),%a2
	move.b	0(%a1,%d1.w),(%a0)
	lea	16(%a0),%a0
	dbra	%d3,2b
9:	movem.l	(%sp)+,%d2-%d3/%a2
	rts

| ---------------- GEMDOS-Dateizugriff ----------------
| short f_open(const char *name, short mode)
	.globl	f_open
f_open:
	move.w	10(%sp),-(%sp)
	move.l	6(%sp),-(%sp)
	move.w	#0x3d,-(%sp)
	trap	#1
	addq.l	#8,%sp
	rts
| short f_create(const char *name)
	.globl	f_create
f_create:
	clr.w	-(%sp)
	move.l	6(%sp),-(%sp)
	move.w	#0x3c,-(%sp)
	trap	#1
	addq.l	#8,%sp
	rts
| long f_read(short h, long len, void *buf)  /  f_write
	.globl	f_read
f_read:
	move.w	#0x3f,%d0
	bra.s	1f
	.globl	f_write
f_write:
	move.w	#0x40,%d0
1:	move.l	12(%sp),-(%sp)
	move.l	12(%sp),-(%sp)
	move.w	14(%sp),-(%sp)
	move.w	%d0,-(%sp)
	trap	#1
	lea	12(%sp),%sp
	rts
| void f_close(short h)
	.globl	f_close
f_close:
	move.w	6(%sp),-(%sp)
	move.w	#0x3e,-(%sp)
	trap	#1
	addq.l	#4,%sp
	rts
