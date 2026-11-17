; tss_asm.s
global tss_flush
tss_flush:
	mov ax, 0x28 	; TSS selector (index 5*8)
	ltr ax			; load task register
	ret