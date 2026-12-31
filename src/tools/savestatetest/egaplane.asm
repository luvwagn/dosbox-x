; nasm -f bin -o EGAPLANE.COM egaplane.asm
; Run with machine=ega, 256 KB video RAM, core=dynamic on AAR.
; Save on the blue stripe, tap right Shift to turn it green, then load
; the state. Tap left Shift on the restored blue stripe to check all planes.
; Do not change the map mask between loading and the stores under test.
	org 100h
	cpu 386
	mov ax,10h
	int 10h
	mov ax,0a000h
	mov es,ax
	mov ax,40h
	mov fs,ax
	cld
	mov dx,3c4h
	mov ax,0f02h
	out dx,ax
	mov dword [es:1000h],0a5a5a5a5h
	mov ax,0102h
	out dx,ax
	call stripe
.wait:	test byte [fs:17h],2
	jnz check
	test byte [fs:17h],1
	jz .wait
	call clear
	mov ax,0202h
	out dx,ax
	call stripe
.load:	test byte [fs:17h],2
	jz .load
	jmp fail

check:	; Warm the page after the TLB flush. The first access can go through
	; the checked handler, which always uses the current mask.
	mov byte [es:1010h],0
	mov byte [es:1000h],12h
	mov word [es:1002h],5634h
	mov dx,3ceh
	mov ax,4
	mov ecx,5634a512h
.plane:	out dx,ax
	cmp [es:1000h],ecx
	jne fail
	mov ecx,0a5a5a5a5h
	inc ah
	cmp ah,4
	jb .plane
	mov dx,passed
	jmp done
fail:	mov dx,failed
done:	push dx
	mov ax,3
	int 10h
	pop dx
	mov ah,9
	int 21h
	ret

clear:	xor ax,ax
	jmp fill
stripe:	mov ax,0ffffh
fill:	xor di,di
	mov cx,320
	rep stosw
	ret

passed	db 'EGAPLANE PASS',13,10,'$'
failed	db 'EGAPLANE FAIL',13,10,'$'
