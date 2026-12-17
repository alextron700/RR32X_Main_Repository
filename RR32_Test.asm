
; hello world test
define Terminal = 0x83764625

STJ print_string
JMP
String_table:
TABLE[P"Hello, World!"]

print_string:
	ADD R00, 0, String_table
	ADD R01, 0, -1
	XOR R02, R02, R02
	XOR R04, R04, R04
loop:
		BYTESEL R01
		LDM R02, M$[(R00 + R04)(W08)]
		MULL R03, 8, R02
		SHR.C R02,R02, R03
		BYTESEL 0
		STM R02, M$[Terminal]
		AND R03, R01, 0x03
		STJ dont_advance
		JNE R03, 0
			ADD R00, R00, 1
dont_advance:
		SUB R01, R01, 1
	STJ loop
	JNE R03, 0



; ABI Demo, simple
define a = 15
define b = 12
STJ Main
JMP

ArgumentTable:
TABLE[0,0,0,0]
ReturnTable:
TABLE[0,0,0,0]
Add:
	ADD R02, 0, ArgumentTable
	LDM R00 M$[R02 + 0]
	LDM R01 M$[R02 + 1]
	ADD R02, R00, R01
	STM R02, M$[ReturnTable]
	RET

Main:
	LDM R00, M$[a]
	LDM R01, M$[b]
	ADD R02, 0, ArgumentTable
	STM R00, M$[R02 + 0]
	STM R01, M$[R02 + 1]
	CAL Add
	LDM R00, M$[ReturnTable]


; ABI Demo, more properly:

define a = 15
define b = 12

STJ Main
JMP

ArgumentTable:
TABLE[0,0,0,0]
ReturnTable:
TABLE[0,0,0,0]

CurrentBank:
TABLE[0]
Add:
	EAM.SET R01
	LDM R04, M$[R00 + 0]
	LDM R05, M$[R00 + 1]
	ADD R06, R04, R05
	EAM.SET R02
	STM R06, M$[R03 + 0]
	RET


Main:
	LDM R00 M$[a]
	LDM R01 M$[b]
	ADD R02, 0, ArgumentTable
	STM R00, M$[R02 + 0]
	STM R01, M$[R02 + 1]
	EAM.GET R00
	STM R00, M$[CurrentBank]

;load pointers to argument and return table pointers.
	EAM.SET ArgumentTable.
	ADD R00,0, ArgumentTable
	EAM.GET R01

	ADD R02, 0, ReturnTable
	EAM.SET ReturnTable	
	EAM.GET R03
; actually call Add 
	EAM.SET Add
	CAL Add
	LDM R00 M$[ReturnTable]


; demo routine
LDM R00 M$[array]
XOR R01, R01, R01
LDM R08, M$[length] 
XOR R02, R02, R02 ; sum
XOR R03, R03, R03 ; negcount
ADD R04, 0, 0xFFFF'FFFF ; min
ADD R05, 0, R04 ; max
loop:
	LDM R07, M$[R00 + R01]
	ADD R02, R02, R07
	STJ positive
	JGE R07, 0
		ADD R03, R03, 1
positive: 
	STJ thicc
	JGT R07,R04
		SUB R04, R07, 0
thicc: 
	STJ notsothicc 
	JLT.U R07, R05
		SUB R05, R07, 0
notsothicc: 
	STJ loop
	IJLT R01,R08
STM R02, M$[return0]
STM R03, M$[return1]
STM R04, M$[return2]
STM R05, M$[return3]
RET
