// RR32X_Assembler.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
/*
* 
SAMPLE.asm
							define Terminal = 0x83764625

0x1A400000 00000006          STJ print_string ; branch to print_string subroutine
0x1E000000                   JMP
                  StringTable:
0x48656C6C 6F205772 6C642100 TABLE[P"Hello World!"]

print_string:
0x0200C0C0 00000000 00000003  ADD R00, 0, StringTable ; *string
0x0201C0C0 00000000 FFFFFFFF  ADD R01, 0, -1 ; byte_portion
0x0A020202                    XOR R02, R02, R02
                         loop:
0x3F000100                    BYTESEL R01
0x18820080                    LDM R02(W08) M$[(R00)(W08)]
0x1403C001 00000008           MULL R03, 8, R01
0x0E020203                    SHL.C R02,R02,R03
0x3F00C000 00000000           BYTESEL 0 ;set to least significant byte
0x19400082 83764625           STM M$[Terminal] R02(W08)
0x0603020C 00000003           AND R03, R01, 0x03 ; byte_portion & 0x03
0x1A400000 0000001E           STJ dont_advance ; don't advance if byte_portion & 0x03 != 0
0x1E0503C0 00000000           JNE R03, 0 ; check if byte_portion & 0x03 != 0
0x020000C0 00000001           ADD R00, R00, 1 ; *string++
                 dont_advance:
0x040101C0 00000001           SUB R01, R01, 1 ; byte_portion--
0x1A400000 0000000D           STJ loop ; go back to the top of the loop
0x1E050000			          JNE R02, 0
0x3E000000					  HLT
*/

/*
Welcome to the RR32X Assembler!
Made By: Alexander "Alex" George 
Started: 25-OCT-2026
Github: https://github.com/alextron700/RR32X_Main_Repository/wiki

Built to show what I can do without the aid of artificial intelligence. This project is 100% human written, and I will not use AI to write any code for this project.

*/



#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <bit>
#include <algorithm>
#include <cctype>
#include "ObjectFile.h"
enum tokenType{
	OPCODE,
	REGISTER,
	IMMEDIATE_HEX,
	IMMEDIATE_DEC,
	COMMENT,
	WIDTH_SPECIFIER,
	JUMP_INSTRUCTION,
	LABEL_DEFINE,
	LABEL_REFERENCE,
	MEMORY_ADDRESS,
	DATA_TABLE,
	CLOSE_SQUARE_BRACKET,
	OPEN_SQUARE_BRACKET,
	LABELED_CONSTANT_DEFINE,
	STRING,
	PACKED_STRING,
	IMMEDIATE_FLOAT,
	PLUS,
	EQUALS,
	MINUS,
	COLON,
	PC,
	OPEN_ROUND_BRACKET,
	CLOSE_ROUND_BRACKET,
	BOUNCEBACK_MODE,
};
const std::map<tokenType, std::string> token_names = {
	{OPCODE,"Opcode "},
	{REGISTER,"Register "},
	{IMMEDIATE_HEX,"Immediate (Hex) "},
	{IMMEDIATE_DEC,"Immediate (Dec) "},
	{COMMENT,"Comment "},
	{WIDTH_SPECIFIER,"Width Specifier "},
	{JUMP_INSTRUCTION,"Jump Syntax "},
	{LABEL_DEFINE,"Label Definition "},
	{LABEL_REFERENCE,"Label Reference "},
	{MEMORY_ADDRESS,"Memory Address "},
	{DATA_TABLE,"Data Table "},
	{CLOSE_SQUARE_BRACKET,"Closing Square Bracket ']' "},
	{OPEN_SQUARE_BRACKET,"Open Square Bracket '[' "},
	{LABELED_CONSTANT_DEFINE,"'define' Directive "},
	{STRING,"String "},
	{PACKED_STRING,"Packed String "},
	{IMMEDIATE_FLOAT,"Immediate (Float) "},
	{PLUS,"Plus '+' "},
	{EQUALS,"Equals '=' "},
	{MINUS,"Minus '-' "},
	{COLON,"Colon ':' "},
	{PC,"PC "},
	{OPEN_ROUND_BRACKET,"Open Round Bracket '(' "},
	{CLOSE_ROUND_BRACKET,"Close Round Bracket ')' "},
	{BOUNCEBACK_MODE,"Bounceback token"}
};
// Operand groups for instruction encoding
// Uppers: Present, Lowers: Not Present
enum OperandGroup{
dxy,
Dxy,
dXy,
DXy,
dxY,
DxY,
dXY,
DXY
};
enum stringResult {
	VALID_STRING,
	INVALID_STRING,
	STRING_NOT_FOUND
};
struct Token {
	tokenType type = OPCODE;
	std::string value = "NULL";
};
struct Instruction {
	std::string opcode;
	uint8_t encoding;
	OperandGroup operandGroup;
	bool specialDestination = false; // Indicates if the instruction has a special destination requirement
	bool specialX = false; // Indicates if the instruction has a special X requirement
	bool specialY = false; // Indicates if the instruction has a special Y requirement
};
// Define the instruction set with opcodes, encodings, and operand groups
const std::vector<Instruction> optable = {
	{"EAM.SET",0x00,dXy},
	{"IVR.SET",0x01,DXy},
	{"ADD",0x02,DXY},
	{"ADD.C",0x03,DXY},
	{"SUB",0x04,DXY},
	{"SUB.C",0x05,DXY},
	{"AND",0x06,DXY},
	{"NAND",0x07,DXY},
	{"OR",0x08,DXY},
	{"NOR",0x09,DXY},
	{"XOR",0x0A,DXY},
	{"XNOR",0x0B,DXY},
	{"NOT",0x0C,DXY},
	{"NEG",0x0D,DXY},
	{"SHL.C",0x0E,DXY},
	{"SHR.C",0x0F,DXY},
	{"SHL.A",0x10,DXY },
	{"SHR.A",0x11,DXY },
	{"ROL",0x12,DXY },
	{"ROR",0x13,DXY },
	{"MULL",0x14,DXY },
	{"MULH",0x15,Dxy },
	{"DIV",0x16,DXY },
	{"REM",0x17,Dxy },
	{"LDM",0x18,DXy,false,true,false},
	{"STM",0x19,dXY,false,false,true },
	{"STJ",0x1A,dXy,false,true,false },
	{"CAL",0x1F,dXy,false,true,false},
	{"RET",0x23,dxy },
	{"IRET",0x24,dxy },
	{"FPU.I2F",0x25,DXy },
	{"FPU.ADD",0x26,DXY },
	{"FPU.SUB",0x27,DXY },
	{"FPU.MUL",0x28,DXY },
	{"FPU.DIV",0x29,DXY },
	{"FPU.F2I",0x2A,DXy },
	{"DMA.SRCBANK",0x2B,dXy },
	{"DMA.DSTBANK",0x2C,dXy },
	{"DMA.SRCSTRIDE",0x2D,dXy },
	{"DMA.DSTSTRIDE",0x2E,dXy },
	{"DMA",0x2F,DXY },
	{"DMA.GETCOUNT",0x30,Dxy },
	{"VOP.BANK",0x31,dXy },
	{"VOP.STRIDE",0x32,dXy },
	{"VOP.COUNT",0x33,dXy },
	{"VOP.SET",0x34,dxy },
	{"LDVA",0x35,dXy,false,true,false},
	{"VOP.GO",0x36,dXy,false,true,false },
	{"STVA",0x37,dXy,false,true,false },
	{"VOP.GETGO",0x38,Dxy },
	{"EAM.GET",0x39,Dxy },
	{"IVR.GET",0x3A,DXy },
	{"IVR.GETBANK",0x3B,DXy },
	{"BRK",0x3C,DXY,true,false,false },
	{"CMS",0x3D,DXY,true,true,true },
	{"HLT",0x3E,dxy },
	{"BYTESEL",0x3F,dXy}
};
// all the jump variants and how their conditions are encoded. The syntax may be odd, so here's a breakdown of the syntax:
// JLT = Jump if Less Than
// JEQ = Jump if Equal
// JLE = Jump if Less than or Equal
// JGT = Jump if Greater Than
// JNE = Jump if Not Equal
// JGE = Jump if Greater than or Equal
// JMP = Jump Unconditionally
// JMS = jump mask set (X & Y) == Y
// JMC = jump mask clear (X & Y) == 0
// The .U variants are for unsigned comparisons, .F is for comparisons with floating point numbers, and .FA is for comparisons with floating point numbers using absolute values. 
//D = Decrement, M = Memory, R = pre-operate, I = increment

// M I P F U G E L
const std::map<std::string,Instruction>validJumpInstructions =
{
	{"NIL",Instruction{"NIL",0x00,dxy}},
	{"JLT",Instruction{"JLT",0x01, dXY}},
	{"JEQ",Instruction{"JEQ",0x02,dXY}}, 
	{"JLE",Instruction{"JLE",0x03,dXY}},
	{"JGT",Instruction{"JGT",0x04,dXY}}, 
	{"JNE",Instruction{"JNE",0x05,dXY}},
	{"JGE",Instruction{"JGE",0x06,dXY}},   
	{"JMP",Instruction{"JMP",0x07,dXY}},
	{"JCC",Instruction{"JCC",0x08,dxy}},
	{"JLT.U",Instruction{"JLT.U",0x09, dXY}},
	{"JEQ.U",Instruction{"JEQ.U",0x0A,dXY}},
	{"JLE.U",Instruction{"JLE.U",0x0B,dXY}},
	{"JGT.U",Instruction{"JGT.U",0x0C,dXY}},
	{"JNE.U",Instruction{"JNE.U",0x0D,dXY}},
	{"JGE.U",Instruction{"JGE.U",0x0E,dXY}},
	{"JCS",Instruction{"JCS",0x0F,dxy}},
	{"JVF",Instruction{"JVF",0x10,dXy}},
	{"JLT.F",Instruction{"JLT.F",0x11, dXY}},
	{"JEQ.F",Instruction{"JEQ.F",0x12,dXY}},
	{"JLE.F",Instruction{"JLE.F",0x13,dXY}},
	{"JGT.F",Instruction{"JGT.F",0x14,dXY}},
	{"JNE.F",Instruction{"JNE.F",0x15,dXY}},
	{"JGE.F",Instruction{"JGE.F",0x16,dXY}},
	{"JFN",Instruction{"JFN",0x17,dXy}},
	{"JMC",Instruction{"JMC",0x18,dXY}},
	{"JLT.FA",Instruction{"JLT.FA",0x19, dXY}},
	{"JEQ.FA",Instruction{"JEQ.FA",0x1A,dXY}},
	{"JLE.FA",Instruction{"JLE.FA",0x1B,dXY}},
	{"JGT.FA",Instruction{"JGT.FA",0x1C,dXY}},
	{"JNE.FA",Instruction{"JNE.FA",0x1D,dXY}},
	{"JGE.FA",Instruction{"JGE.FA",0x1E,dXY}},
	{"JMS",Instruction{"JMS",0x1F,dXY}},

	{"UNUSED0",Instruction{"UNUSED",0x20,dxy}},
	{"DJLT",Instruction{"DJLT",0x21, dXY}},
	{"DJEQ",Instruction{"DJEQ",0x22,dXY}},
	{"DJLE",Instruction{"DJLE",0x23,dXY}},
	{"IJGT",Instruction{"IJGT",0x24,dXY}},
	{"IJNE",Instruction{"IJNE",0x25,dXY}},
	{"IJGE",Instruction{"IJGE",0x26,dXY}},
	{"UNUSED1",Instruction{"UNUSED",0x27,dXY}},
	{"UNUSED2",Instruction{"UNUSED",0x28,dXY}},
	{"DJLT.U",Instruction{"DJLT.U",0x29, dXY}},
	{"DJEQ.U",Instruction{"DJEQ.U",0x2A,dXY}},
	{"DJLE.U",Instruction{"DJLE.U",0x2B,dXY}},
	{"IJGT.U",Instruction{"IJGT.U",0x2C,dXY}},
	{"IJNE.U",Instruction{"IJNE.U",0x2D,dXY}},
	{"IJGE.U",Instruction{"IJGE.U",0x2E,dXY}},
	{"UNUSED3",Instruction{"UNUSED",0x2F,dXY}},
	{"UNUSED4",Instruction{"UNUSED",0x30,dXY}},
	{"DJLT.F",Instruction{"DJLT.F",0x31, dXY}},
	{"DJEQ.F",Instruction{"DJEQ.F",0x32,dXY}},
	{"DJLE.F",Instruction{"DJLE.F",0x33,dXY}},
	{"IJGT.F",Instruction{"IJGT.F",0x34,dXY}},
	{"IJNE.F",Instruction{"IJNE.F",0x35,dXY}},
	{"IJGE.F",Instruction{"IJGE.F",0x36,dXY}},
	{"UNUSED5",Instruction{"UNUSED",0x37,dXY}},
	{"IJMC",Instruction{"IJMC",0x38,dXY}},
	{"DJLT.FA",Instruction{"DJLT.FA",0x39, dXY}},
	{"DJEQ.FA",Instruction{"DJEQ.FA",0x3A,dXY}},
	{"DJLE.FA",Instruction{"DJLE.FA",0x3B,dXY}},
	{"IJGT.FA",Instruction{"IJGT.FA",0x3C,dXY}},
	{"IJNE.FA",Instruction{"IJNE.FA",0x3D,dXY}},
	{"IJGE.FA",Instruction{"IJGE.FA",0x3E,dXY}},
	{"DJMS",Instruction{"DJMS",0x3F,dXY}},


	{"UNUSED6",Instruction{"UNUSED",0x40,dXY}},
	{"IJLT",Instruction{"IJLT",0x41, dXY}},
	{"IJEQ",Instruction{"IJEQ",0x42,dXY}},
	{"IJLE",Instruction{"IJLE",0x43,dXY}},
	{"DJGT",Instruction{"DJGT",0x44,dXY}},
	{"DJNE",Instruction{"DJNE",0x45,dXY}},
	{"DJGE",Instruction{"DJGE",0x46,dXY}},
	{"UNUSED7",Instruction{"UNUSED",0x47,dXY}},
	{"UNUSED8",Instruction{"UNUSED",0x48,dXY}},
	{"IJLT.U",Instruction{"IJLT.U",0x49, dXY}},
	{"IJEQ.U",Instruction{"IJEQ.U",0x4A,dXY}},
	{"IJLE.U",Instruction{"IJLE.U",0x4B,dXY}},
	{"DJGT.U",Instruction{"DJGT.U",0x4C,dXY}},
	{"DJNE.U",Instruction{"DJNE.U",0x4D,dXY}},
	{"DJGE.U",Instruction{"DJGE.U",0x4E,dXY}},
	{"UNUSED9",Instruction{"UNUSED",0x4F,dXY}},
	{"UNUSEDA",Instruction{"UNUSED",0x50,dXY}},
	{"IJLT.F",Instruction{"IJLT.F",0x51, dXY}},
	{"IJEQ.F",Instruction{"IJEQ.F",0x52,dXY}},
	{"IJLE.F",Instruction{"IJLE.F",0x53,dXY}},
	{"DJGT.F",Instruction{"DJGT.F",0x54,dXY}},
	{"DJNE.F",Instruction{"DJNE.F",0x55,dXY}},
	{"DJGE.F",Instruction{"DJGE.F",0x56,dXY}},
	{"UNUSEDB",Instruction{"UNUSED",0x57,dXY}},
	{"DJMC",Instruction{"DJMC",0x58,dXY}},
	{"IJLT.FA",Instruction{"IJLT.FA",0x59, dXY}},
	{"IJEQ.FA",Instruction{"IJEQ.FA",0x5A,dXY}},
	{"IJLE.FA",Instruction{"IJLE.FA",0x5B,dXY}},
	{"DJGT.FA",Instruction{"DJGT.FA",0x5C,dXY}},
	{"DJNE.FA",Instruction{"DJNE.FA",0x5D,dXY}},
	{"DJGE.FA",Instruction{"DJGE.FA",0x5E,dXY}},
	{"IJMS",Instruction{"IJMS",0x5F,dXY}},

	{"UNUSEDC",Instruction{"UNUSED",0x60,dXY}},
	{"IJLT.R",Instruction{"IJLT.R",0x61, dXY}},
	{"IJEQ.R",Instruction{"IJEQ.R",0x62,dXY}},
	{"IJLE.R",Instruction{"IJLE.R",0x63,dXY}},
	{"DJGT.R",Instruction{"DJGT.R",0x64,dXY}},
	{"DJNE.R",Instruction{"DJNE.R",0x65,dXY}},
	{"DJGE.R",Instruction{"DJGE.R",0x66,dXY}},
	{"UNUSEDD",Instruction{"UNUSED",0x67,dXY}},
	{"UNUSEDE",Instruction{"UNUSED",0x68,dXY}},
	{"DJLT.UR",Instruction{"DJLT.UR",0x69, dXY}},
	{"DJEQ.UR",Instruction{"DJEQ.UR",0x6A,dXY}},
	{"DJLE.UR",Instruction{"DJLE.UR",0x6B,dXY}},
	{"IJGT.UR",Instruction{"IJGT.UR",0x6C,dXY}},
	{"IJNE.UR",Instruction{"IJNE.UR",0x6D,dXY}},
	{"IJGE.UR",Instruction{"IJGE.UR",0x6E,dXY}},
	{"UNUSEDF",Instruction{"UNUSED",0x6F,dXY}},
	{"UNUSED10",Instruction{"UNUSED",0x70,dXY}},
	{"DJLT.FR",Instruction{"DJLT.FR",0x71, dXY}},
	{"DJEQ.FR",Instruction{"DJEQ.FR",0x72,dXY}},
	{"DJLE.FR",Instruction{"DJLE.FR",0x73,dXY}},
	{"IJGT.FR",Instruction{"IJGT.FR",0x74,dXY}},
	{"IJNE.FR",Instruction{"IJNE.FR",0x75,dXY}},
	{"IJGE.FR",Instruction{"IJGE.FR",0x76,dXY}},
	{"UNUSED11",Instruction{"UNUSED",0x77,dXY}},
	{"IJMC.R",Instruction{"DJMC.R",0x78,dXY}},
	{"DJLT.FAR",Instruction{"IJLT.FAR",0x79, dXY}},
	{"DJEQ.FAR",Instruction{"IJEQ.FAR",0x7A,dXY}},
	{"DJLE.FAR",Instruction{"IJLE.FAR",0x7B,dXY}},
	{"DJGT.FAR",Instruction{"DJGT.FAR",0x7C,dXY}},
	{"IJNE.FAR",Instruction{"DJNE.FAR",0x7D,dXY}},
	{"IJGE.FAR",Instruction{"DJGE.FAR",0x7E,dXY}},
	{"IJMS.R",Instruction{"IJMS.R",0x7F,dXY}},

	{ "UNUSED12",Instruction{"UNUSED",0x80,dXY} },
	{ "JLT.M",Instruction{"JLT.M",0x81, dXY,false,true,false} },
	{ "JEQ.M",Instruction{"JEQ.M",0x82,dXY,false,true,false} },
	{ "JLE.M",Instruction{"JLE.M",0x83,dXY,false,true,false} },
	{ "JGT.M",Instruction{"JGT.M",0x84,dXY,false,true,false} },
	{ "JNE.M",Instruction{"JNE.M",0x85,dXY,false,true,false} },
	{ "JGE.M",Instruction{"JGE.M",0x86,dXY,false,true,false} },
	{ "UNUSED13",Instruction{"UNUSED",0x87,dxy} },
	{ "UNUSED14",Instruction{"UNUSED",0x88,dxy} },
	{ "JLT.UM",Instruction{"JLT.UM",0x89, dXY,false,true,false} },
	{ "JEQ.UM",Instruction{"JEQ.UM",0x8A,dXY,false,true,false} },
	{ "JLE.UM",Instruction{"JLE.UM",0x8B,dXY,false,true,false} },
	{ "JGT.UM",Instruction{"JGT.UM",0x8C,dXY,false,true,false} },
	{ "JNE.UM",Instruction{"JNE.UM",0x8D,dXY,false,true,false} },
	{ "JGE.UM",Instruction{"JGE.UM",0x8E,dXY,false,true,false} },
	{ "UNUSED15",Instruction{"UNUSED",0x8F,dxy} },
	{ "JVF.M",Instruction{"JVF.M",0x90,dXy,false,true,false}},
	{ "JLT.FM",Instruction{"JLT.FM",0x91, dXY,false,true,false} },
	{ "JEQ.FM",Instruction{"JEQ.FM",0x92,dXY,false,true,false} },
	{ "JLE.FM",Instruction{"JLE.FM",0x93,dXY,false,true,false} },
	{ "JGT.FM",Instruction{"JGT.FM",0x94,dXY,false,true,false} },
	{ "JNE.FM",Instruction{"JNE.FM",0x95,dXY,false,true,false} },
	{ "JGE.FM",Instruction{"JGE.FM",0x96,dXY,false,true,false} },
	{ "JFN.M",Instruction{"JFN.M",0x97,dXy,false,true,false} },
	{ "JMC.M",Instruction{"JMC.M",0x98,dXY,false,true,false} },
	{ "JLT.FAM",Instruction{"JLT.FAM",0x99, dXY,false,true,false} },
	{ "JEQ.FAM",Instruction{"JEQ.FAM",0x9A,dXY,false,true,false} },
	{ "JLE.FAM",Instruction{"JLE.FAM",0x9B,dXY,false,true,false} },
	{ "JGT.FAM",Instruction{"JGT.FAM",0x9C,dXY,false,true,false} },
	{ "JNE.FAM",Instruction{"JNE.FAM",0x9D,dXY,false,true,false} },
	{ "JGE.FAM",Instruction{"JGE.FAM",0x9E,dXY,false,true,false} },
	{ "JMS.M",Instruction{"JMS.M",0x9F,dXY,false,true,false} },

	{ "UNUSED16",Instruction{"UNUSED",0xA0,dXY,false,true,false} },
	{ "DJLT.M",Instruction{"DJLT.M",0xA1, dXY,false,true,false} },
	{ "DJEQ.M",Instruction{"DJEQ.M",0xA2,dXY,false,true,false} },
	{ "DJLE.M",Instruction{"DJLE.M",0xA3,dXY,false,true,false} },
	{ "DJGT.M",Instruction{"IJGT.M",0xA4,dXY,false,true,false} },
	{ "DJNE.M",Instruction{"IJNE.M",0xA5,dXY,false,true,false} },
	{ "DJGE.M",Instruction{"IJGE.M",0xA6,dXY,false,true,false} },
	{ "UNUSED17",Instruction{"UNUSED",0xA7,dXY,false,true,false} },
	{ "UNUSED18",Instruction{"UNUSED",0xA8,dXY,false,true,false} },
	{ "DJLT.UM",Instruction{"DJLT.UM",0xA9, dXY,false,true,false} },
	{ "DJEQ.UM",Instruction{"DJEQ.UM",0xAA,dXY,false,true,false} },
	{ "DJLE.UM",Instruction{"DJLE.UM",0xAB,dXY,false,true,false} },
	{ "IJGT.UM",Instruction{"IJGT.UM",0xAC,dXY,false,true,false} },
	{ "IJNE.UM",Instruction{"IJNE.UM",0xAD,dXY,false,true,false} },
	{ "IJGE.UM",Instruction{"IJGE.UM",0xAE,dXY,false,true,false} },
	{ "UNUSED19",Instruction{"UNUSED",0xAF,dXY,false,true,false} },
	{ "UNUSED1A",Instruction{"UNUSED",0xB0,dXY,false,true,false} },
	{ "DJLT.FM",Instruction{"DJLT.FM",0xB1,dXY,false,true,false} },
	{ "DJEQ.FM",Instruction{"DJEQ.FM",0xB2,dXY,false,true,false} },
	{ "DJLE.FM",Instruction{"DJLE.FM",0xB3,dXY,false,true,false} },
	{ "DJGT.FM",Instruction{"IJGT.FM",0xB4,dXY,false,true,false} },
	{ "DJNE.FM",Instruction{"IJNE.FM",0xB5,dXY,false,true,false} },
	{ "DJGE.FM",Instruction{"IJGE.FM",0xB6,dXY,false,true,false} },
	{ "UNUSED1B",Instruction{"UNUSED",0xB7,dXY,false,true,false} },
	{ "IJMC.M",Instruction{"IJMC.M",0xB8,dXY,false,true,false} },
	{ "DJLT.FAM",Instruction{"DJLT.FAM",0xB9, dXY,false,true,false} },
	{ "DJEQ.FAM",Instruction{"DJEQ.FAM",0xBA,dXY,false,true,false} },
	{ "DJLE.FAM",Instruction{"DJLE.FAM",0xBB,dXY,false,true,false} },
	{ "DJGT.FAM",Instruction{"IJGT.FAM",0xBC,dXY,false,true,false} },
	{ "IJNE.FAM",Instruction{"IJNE.FAM",0xBD,dXY,false,true,false} },
	{ "IJGE.FAM",Instruction{"IJGE.FAM",0xBE,dXY,false,true,false} },
	{ "DJMS.M",Instruction{"DJMS.M",0xBF,dXY,false,true,false} },


	{ "UNUSED1C",Instruction{"UNUSED",0xC0,dXY,false,true,false} },
	{ "IJLT.M",Instruction{"IJLT.M",0xC1, dXY,false,true,false} },
	{ "IJEQ.M",Instruction{"IJEQ.M",0xC2,dXY,false,true,false} },
	{ "IJLE.M",Instruction{"IJLE.M",0xC3,dXY,false,true,false} },
	{ "DJGT.M",Instruction{"DJGT.M",0xC4,dXY,false,true,false} },
	{ "DJNE.M",Instruction{"DJNE.M",0xC5,dXY,false,true,false} },
	{ "DJGE.M",Instruction{"DJGE.M",0xC6,dXY,false,true,false} },
	{ "UNUSED1D",Instruction{"UNUSED",0xC7,dXY,false,true,false} },
	{ "UNUSED1E",Instruction{"UNUSED",0xC8,dXY,false,true,false} },
	{ "IJLT.UM",Instruction{"IJLT.UM",0xC9, dXY,false,true,false} },
	{ "IJEQ.UM",Instruction{"IJEQ.UM",0xCA,dXY,false,true,false} },
	{ "IJLE.UM",Instruction{"IJLE.UM",0xCB,dXY,false,true,false} },
	{ "DJGT.UM",Instruction{"DJGT.UM",0xCC,dXY,false,true,false} },
	{ "DJNE.UM",Instruction{"DJNE.UM",0xCD,dXY,false,true,false} },
	{ "DJGE.UM",Instruction{"DJGE.UM",0xCE,dXY,false,true,false} },
	{ "UNUSED1F",Instruction{"UNUSED",0xCF,dXY,false,true,false} },
	{ "UNUSED20",Instruction{"UNUSED",0xD0,dXY,false,true,false} },
	{ "IJLT.FM",Instruction{"IJLT.FM",0xD1, dXY,false,true,false} },
	{ "IJEQ.FM",Instruction{"IJEQ.FM",0xD2,dXY,false,true,false} },
	{ "IJLE.FM",Instruction{"IJLE.FM",0xD3,dXY,false,true,false} },
	{ "DJGT.FM",Instruction{"DJGT.FM",0xD4,dXY,false,true,false} },
	{ "DJNE.FM",Instruction{"DJNE.FM",0xD5,dXY,false,true,false} },
	{ "DJGE.FM",Instruction{"DJGE.FM",0xD6,dXY,false,true,false} },
	{ "UNUSED21",Instruction{"UNUSED",0xD7,dXY,false,true,false} },
	{ "DJMC.M",Instruction{"DJMC.M",0xD8,dXY,false,true,false} },
	{ "IJLT.FAM",Instruction{"IJLT.FAM",0xD9, dXY,false,true,false} },
	{ "IJEQ.FAM",Instruction{"IJEQ.FAM",0xDA,dXY,false,true,false} },
	{ "IJLE.FAM",Instruction{"IJLE.FAM",0xDB,dXY,false,true,false} },
	{ "DJGT.FAM",Instruction{"DJGT.FAM",0xDC,dXY,false,true,false} },
	{ "DJNE.FAM",Instruction{"DJNE.FAM",0xDD,dXY,false,true,false} },
	{ "DJGE.FAM",Instruction{"DJGE.FAM",0xDE,dXY,false,true,false} },
	{ "IJMS.M",Instruction{"IJMS.M",0xDF,dXY,false,true,false} },

	{ "UNUSED22",Instruction{"UNUSED",0xE0,dXY,false,true,false} },
	{ "IJLT.RM",Instruction{"IJLT.RM",0xE1, dXY,false,true,false} },
	{ "IJEQ.RM",Instruction{"IJEQ.RM",0xE2,dXY,false,true,false} },
	{ "IJLE.RM",Instruction{"IJEQ.RM",0xE3,dXY,false,true,false} },
	{ "DJGT.RM",Instruction{"DJGT.RM",0xE4,dXY,false,true,false} },
	{ "DJNE.RM",Instruction{"DJNE.RM",0xE5,dXY,false,true,false} },
	{ "DJGE.RM",Instruction{"DJNE.RM",0xE6,dXY,false,true,false} },
	{ "UNUSED23",Instruction{"UNUSED",0xE7,dXY,false,true,false} },
	{ "UNUSED24",Instruction{"UNUSED",0xE8,dXY,false,true,false} },
	{ "IJLT.URM",Instruction{"IJLT.URM",0xE9, dXY,false,true,false} },
	{ "IJEQ.URM",Instruction{"IJEQ.URM",0xEA,dXY,false,true,false} },
	{ "IJLE.URM",Instruction{"IJLE.URM",0xEB,dXY,false,true,false} },
	{ "DJGT.URM",Instruction{"DJGT.URM",0xEC,dXY,false,true,false} },
	{ "DJNE.URM",Instruction{"DJNE.URM",0xED,dXY,false,true,false} },
	{ "DJGE.URM",Instruction{"DJGE.URM",0xEE,dXY,false,true,false} },
	{ "UNUSED25",Instruction{"UNUSED",0xEF,dXY,false,true,false} },
	{ "UNUSED26",Instruction{"UNUSED",0xF0,dXY,false,true,false} },
	{ "IJLT.FRM",Instruction{"IJLT.FRM",0xF1, dXY,false,true,false} },
	{ "IJEQ.FRM",Instruction{"IJEQ.FRM",0xF2,dXY,false,true,false} },
	{ "IJLE.FRM",Instruction{"IJLE.FRM",0xF3,dXY,false,true,false} },
	{ "DJGT.FRM",Instruction{"DJGT.FRM",0xF4,dXY,false,true,false} },
	{ "DJNE.FRM",Instruction{"DJNE.FRM",0xF5,dXY,false,true,false} },
	{ "DJGE.FRM",Instruction{"DJGE.FRM",0xF6,dXY,false,true,false} },
	{ "UNUSED27   ",Instruction{"UNUSED",0xF7,dXY,false,true,false} },
	{ "DJMC.RM",Instruction{"DJMC.RM",0xF8,dXY,false,true,false} },
	{ "IJLT.FARM",Instruction{"IJLT.FARM",0xF9, dXY,false,true,false} },
	{ "IJEQ.FARM",Instruction{"IJEQ.FARM",0xFA,dXY,false,true,false} },
	{ "IJLE.FARM",Instruction{"IJLE.FARM",0xFB,dXY,false,true,false} },
	{ "DJGT.FARM",Instruction{"DJGT.FARM",0xFC,dXY,false,true,false} },
	{ "DJNE.FARM",Instruction{"DJNE.FARM",0xFD,dXY,false,true,false} },
	{ "DJGE.FARM",Instruction{"DJGE.FARM",0xFE,dXY,false,true,false} },
	{ "IJMS.RM",Instruction{"IJMS.RM",0xFF,dXY,false,true,false} },

};
// Function to find an instruction in the optable by opcode
const Instruction* findInstruction(const std::string& opcode) {
	for (const auto& instruction : optable) {
		if (opcode == instruction.opcode) {
			return &instruction;
		}
	}
	return nullptr; // Return nullptr if not found
}
const Instruction* findJump(const std::string& code)
{
	if (validJumpInstructions.find(code) != validJumpInstructions.end())
	{
		return &validJumpInstructions.at(code);
	}
	return nullptr;
}
// find a jump condition from the table of valid conditions
bool isJumpInstruction(const std::string& opcode) {
	if (validJumpInstructions.find(opcode) != validJumpInstructions.end())
	{
		return true;
	}
	return false;
}
// This here is for later
// Function to compare two strings case-insensitively
bool compareStrings(const std::string& str1, const std::string& str2) {
	if (str1.length() != str2.length()) {
		return false;
	}
	for (size_t i = 0; i < str1.length(); ++i) {
		if (tolower(str1[i]) != tolower(str2[i])) {
			return false;
		}
	} 
	return true;
}
// Function to check if a string is a valid width specifier
bool isWidthSpecifier(const std::string& str) {
	if (str.length() < 5) {
		return false;
	}
	const std::vector<std::string> validSpecifiers = { "(W08)","(L16)","(H16)","(W32)"};

	for (const auto& specifier : validSpecifiers) {
		if (compareStrings(str, specifier)) {
			return true;
		}
	}
	return false;
}
// Function to check if a string is a valid immediate hex value (e.g., 0x1A2B3C)
uint32_t lastHex = 0;
bool isImmediateHex(const std::string& str) {
	std::string filtered;
	for (auto s : str)
	{
		if (s != '\'')
		{
			filtered += s;
		}
	}
	if (filtered.length() < 3 || filtered[0] != '0' || filtered[1] != 'x') {
		return false;
	}
	unsigned int hexValue;
	std::string hexStr = filtered.substr(2, std::min(static_cast<int>(filtered.length() - 2), 10));
	for (size_t i = 2; i < filtered.length(); ++i) {
		if (!isxdigit(filtered[i])) {
			return false;
		}
		sscanf(hexStr.c_str(), "%x", &hexValue);
		sscanf(hexStr.c_str(), "%X", &hexValue);
		lastHex = hexValue;
		if (hexValue < 0 || hexValue > 0xFFFFFFFF) {
			return false;
		}
	}
	return true;
}
// Function to check if a string is a valid immediate decimal value (e.g., -12345)
int32_t decSigned = 0;
bool isImmediateDec(const std::string& str) {
	std::string filtered;
	for (auto s : str)
	{
		if (s != '\'' )
		{
			filtered += s;
		}
	}
	if (filtered.empty()) {
		return false;
	}
	
	if (filtered.length() > 50) {
		return false;
	}
	bool allowMinus = true;
	int decValueSigned;
	std::string decStrSigned = filtered.substr(0,filtered.length());
	std::string decStrUnsigned = filtered.substr(0, std::min(static_cast<int>(filtered.length()), 11));
	for (unsigned char c : filtered) {
		if (!isdigit(c)) {
			if (c == '-' && allowMinus) {
				allowMinus = false;
				continue;
			}
			return false;
		}
		int test = sscanf(decStrSigned.c_str(), "%d", &decValueSigned);
		decSigned = decValueSigned;
		if (decValueSigned < -2147483648 || decValueSigned > 2147483647) {
			return false;
		}
	}
	return true;
}
float FValue = 0.0f;
//validate floating point immediates
bool isImmediateFloat(const std::string& str) {
	if (str.empty()) {
		return false;
	}
	bool hasDecimalPoint = false;
	bool allowMinus = true;
	float fValue;
	for (unsigned char c : str) {
		if (!isdigit(c)) {
			if (c == '-' && allowMinus) {
				allowMinus = false;
				continue;
			}
			else if (c == '-' && !allowMinus)
			{
				return false;
			}
			if (c == '.' && !hasDecimalPoint) {
				hasDecimalPoint = true;
				continue;
			}
			else if (c == '.' && hasDecimalPoint)
			{
				return false;
			}
			
		}
		if(sscanf(str.c_str(), "%f", &fValue) != 1)
		{
			return false;
		}
	}
	return true;
}
// Check if the string is a valid register (e.g., R00, R01, ..., R3F)
int registerNum;
bool isRegister(const std::string& str) {
	if (str.length() < 3|| str[0] != 'R') {
		return false;
	}
	int regNum;
	std::string regNumStr = str.substr(1,2);
	for (size_t i = 1; i < str.length(); ++i) {
		if (!isxdigit(str[i])) {
			return false;
		}
		sscanf(regNumStr.c_str(), "%x", &regNum);
		if (regNum < 0 || regNum > 63) {
			return false;
		}
		registerNum = regNum;
		 
	}
	return true;
}
// get ready for an excruciatingly stupid hack. 
bool avertedBug = false;
// Function to determine if a space should be inserted after a specific index in the string
bool shouldInsertSpace(std::string& str, int index) {
	if (str.empty()) {
		return false;
	}
	if (index <= 0 || index >= str.length()) {
		return false;
	}
	std::string testStr = str.substr(index, 2);
	std::vector<unsigned char> xchartests = { '+','-','(',']' };
	for (auto x : xchartests)
	{
		if (isxdigit(testStr[0]) && testStr[1] == x)
		{
			return true;
		}
	}
	std::vector<unsigned char> charxtests = { '+','['};
	for (auto c : charxtests)
	{
		if (testStr[0] == c && isxdigit(testStr[1]))
		{
			return true;
		}
	}
	if (testStr[0] == '[')
	{
		return true;
	}
	/*
	This is a list of the most important modes we must support, expressed in their syntax:
	M$[BB(R01):([R02 + R03])(L16)]
	M$[PC+R01]
	M$[R01+=R02]
	M$[PC-R03]
	M$[[PC]+R02]
	M$[[PC-91]+23]
	*/
	std::vector<std::string> testStrings = {"):",":(","([","])","+R","-R","=R","+=","-=","]+","]-",")(","++","--","+-","-+",")]","(R","\"]"};
	for(int s = 0; s < testStrings.size();s++)
	{
		
		if (testStr == testStrings[s])
		{
			if (testStrings[s] == "):" || testStrings[s] == ")(" || testStrings[s] == "]," || testStrings[s] == "] ")
			{
				str.insert(index, " ");
				str.insert(index + 2, " ");
				avertedBug = true;
				return false;
			}
			return true;
		}
		
	}
	return false;
}
// Function to check if a string is a valid opcode
bool isOpcode(const std::string& str) {
	for (const auto& instruction : optable) {
		if (compareStrings(str, instruction.opcode)) {
			return true;
		}
	}
	//std::cout << "Error: Invalid opcode: '" << str << "'!" << std::endl;
	return false;
}
// return the ones and zeros to encode a value
uint32_t turnIntoBitpattern(const Token& Value)
{
	std::string filtered;
	for (auto c : Value.value)
	{
		if (c != '\'')
		{
			filtered += c;
		}
	}
	if (Value.type == IMMEDIATE_HEX)
	{
		isImmediateHex(filtered);
		return lastHex;
	}
	if (Value.type == IMMEDIATE_DEC)
	{
		isImmediateDec(filtered);
		return static_cast<uint32_t>(decSigned);
	}
	if (Value.type == IMMEDIATE_FLOAT)
	{
		isImmediateFloat(filtered);
		return std::bit_cast<uint32_t>(FValue);
	}
	if (Value.type == REGISTER)
	{
		isRegister(Value.value);
		return registerNum;
	}
	if (Value.type == WIDTH_SPECIFIER)
	{
		if (Value.value == "(W32)")
		{
			return 0;
		}
		else if (Value.value == "(L16)")
		{
			return 1;
		}
		else if (Value.value == "(W08)")
		{
			return 2;
		}
		else if (Value.value == "(H16)")
		{
			return 3;
		}
	}
	return 0;
}
// turn one line into an array of tokens
std::vector<Token> tokenizeLine(const std::string& line, uint64_t lineNo = 0) 
{
	avertedBug = false;
	bool isComment = false;
	std::vector<Token> tokens;
	if (line.empty()) {
		return tokens;
	}
		std::string L = line;
		for (int i = 0; i < L.length(); ++i) {

			if (isspace(L[i])) {
				continue;
			}
			std::string tokenValue;
			int length_dbg = tokens.size();
			
			if (L[i] == '"' || (L[i] == 'P' && i + 1 < L.length() && L[i + 1] == '"'))
			{
				bool isPString = (L[i] == 'P' && i + 1 < L.length() && L[i + 1] == '"');
				bool foundClosingQuote = false;
				tokenValue += L[i++];
				while (i < L.length()) 
				{
					tokenValue += L[i];
					if (!isPString)
					{
						if (L[i] == '"' && (i == 0 || L[i - 1] != '\\'))
						{
							foundClosingQuote = true;
							break;
						}
					}
					else {
						isPString = false;
					}
					++i;
				}
				if (!foundClosingQuote) {
					std::cerr << "Error: Strings must have a closing quote at the end of the same line they started." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return tokens;
				}
			}
			else {


				while (i < L.length() && !(isspace(L[i]) || L[i] == ','))
				{
					tokenValue += L[i];
					if (shouldInsertSpace(L, i)) {
						// Skip the next unsigned character (the '(')
						++i;
						L.insert(i, " ");
						break;

					}
					else if (avertedBug && tokenValue.size() > 1)
					{
						tokenValue.erase(tokenValue.size() - 1);
						avertedBug = false;
						//i++;
						break;
					}

					++i;

				}
			}
			Token token;
			if (tokenValue.empty())
			{
				continue;
			}
			if (isOpcode(tokenValue)) {
				token.type = OPCODE;

			}
			else if (isRegister(tokenValue)) {
				token.type = REGISTER;
			}
			else if (isImmediateHex(tokenValue)) {
				token.type = IMMEDIATE_HEX;
			}
			else if (isImmediateDec(tokenValue)) {
				token.type = IMMEDIATE_DEC;
			}
			else if (tokenValue[0] == ';') {
				token.type = COMMENT;
				tokenValue = line.substr(i); // Capture the rest of the line as comment
				i = line.length(); // Move to end of line
				isComment = true;
			}
			else if (isWidthSpecifier(tokenValue)) {
				token.type = WIDTH_SPECIFIER;
			}
			else if (isJumpInstruction(tokenValue)) {
				token.type = JUMP_INSTRUCTION;
			}
			else if (tokenValue.back() == ':' && tokenValue.front() != ':') {
				token.type = LABEL_DEFINE;
			}
			else if (tokenValue.substr(0, 3) == "M$[") {
				token.type = MEMORY_ADDRESS;
			}
			else if (compareStrings(tokenValue.substr(0, 6), "TABLE[")) {
				token.type = DATA_TABLE;
			}
			else if (tokenValue[0] == '[') {
				token.type = OPEN_SQUARE_BRACKET;
			}
			else if (tokenValue[0] == ']') {
				token.type = CLOSE_SQUARE_BRACKET;
			}
			else if (tokenValue[0] == '(')
			{
				token.type = OPEN_ROUND_BRACKET;
			}
			else if (tokenValue[0] == ')')
			{
				token.type = CLOSE_ROUND_BRACKET;
			}
			else if (tokenValue[0] == '+')
			{
				token.type = PLUS;
			}
			else if (tokenValue[0] == '-')
			{
				token.type = MINUS;
			}
			else if (tokenValue[0] == '=')
			{
				token.type = EQUALS;
			}
			else if (tokenValue[0] == ':')
			{
				token.type = COLON;
			}
			else if (compareStrings(tokenValue.substr(0, 2), "BB"))
			{
				token.type = BOUNCEBACK_MODE;
			}
			else if (compareStrings(tokenValue.substr(0, 2), "PC"))
			{
				token.type = PC;
			}
			else if (compareStrings(tokenValue.substr(0, 6), "define")) {
				token.type = LABELED_CONSTANT_DEFINE;
			}
			else if (isImmediateFloat(tokenValue)) {
				token.type = IMMEDIATE_FLOAT;
			}
			else if (tokenValue.front() == '"' && tokenValue.back() == '"') {
				token.type = STRING;
			}
			else if (compareStrings(tokenValue.substr(0, 2), "P\"") && tokenValue.back() == '"') {
				token.type = PACKED_STRING;
			}
	
			else if (!tokenValue.empty()) {
				token.type = LABEL_REFERENCE;
			}
			else {
				std::cerr << "Error: Unrecognized token: '" << tokenValue << "'!" << std::endl;
				std::cerr << "On line " << lineNo + 1 << std::endl;
				continue; // Skip unrecognized tokens
			}
			token.value = tokenValue;
			tokens.push_back(token);
			if (isComment)
			{
				break;
			}
		}
		std::vector<Token> filteredTokens;
		for (auto& t : tokens)
		{
			if (t.value != "NULL" || t.value.size() != 0 || t.type != OPCODE)
			{
				filteredTokens.push_back(t);
			}
		}
		return filteredTokens;
}
// check that the destination slot is valid
bool validateDest(const std::vector<Token>& tokens, const Instruction* instruction, int startingPoint, bool allowSpecial, uint64_t lineNo = 0, bool needsDest = true)
{
	if (tokens.size() > startingPoint)
	{
		
		// token map of a maxed instruction [label][opcode][SP[Destination]][Width][X][Width][Y][Width][Comment]
		if (tokens.at(startingPoint).type == REGISTER)
		{
			if (tokens.size() <= startingPoint + 1)
			{
				return false;
			}
			if (tokens.at(startingPoint + 1).type == WIDTH_SPECIFIER)
			{
				if (tokens.size() < startingPoint + 2)
				{
					return false;
				}
				if (tokens[startingPoint + 2].type != COMMENT && tokens[startingPoint + 2].type != REGISTER && (allowSpecial && tokens[startingPoint + 2].type == JUMP_INSTRUCTION))
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects a destination register, but found "<< token_names.at(tokens[startingPoint + 2].type) << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
			}
			else {
				if (tokens.size() < startingPoint + 1)
				{
					return false;
				}
				if (tokens.at(startingPoint + 1).type != COMMENT && tokens.at(startingPoint + 1).type != REGISTER && (allowSpecial && tokens.at(startingPoint + 1).type == JUMP_INSTRUCTION))
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects a destination register, but found "<< token_names.at(tokens.at(startingPoint + 1).type)<< std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
			}
		}
		else {
			if (instruction->operandGroup != dXy && instruction->operandGroup != dxY && instruction->operandGroup != dXY)
			{
				std::cerr << "Error: Opcode'" << instruction->opcode << "' requires a destination register!" << std::endl;;
				std::cerr << "On line " << lineNo + 1 << std::endl;
			}
			return false;
		}
		return needsDest;
	}
	else
	{
		std::cerr << "Error: Opcode'" << instruction->opcode << "' requires a destination register !" << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return false;
	}
	return false;
}
// validate a memory expression
int validateMemoryExpression(const Instruction* instruction, const std::vector<Token>& tokens, int startingPoint, uint64_t lineNo = 0)
{
	int scanPoint = startingPoint + 1;
	int idxCount = 0;
	if (instruction->encoding == 0x18 || instruction->encoding == 0x19)
	{
		const std::vector<tokenType> BBTokens = { BOUNCEBACK_MODE,OPEN_ROUND_BRACKET,REGISTER,CLOSE_ROUND_BRACKET,COLON };
		if (tokens.size() - scanPoint >= BBTokens.size())
		{
			for (int i = 0; i < BBTokens.size(); i++)
			{
				if (tokens[scanPoint + i].type == BBTokens[i])
				{
					idxCount++;
				}
			}
		}
		scanPoint += idxCount;
		if (idxCount != 0 && idxCount != BBTokens.size())
		{
			std::cerr << "Error: Incomplete Bounceback token sequence found. Missing a "<< token_names.at(BBTokens[idxCount]) << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return -1;
		}
		if (tokens[scanPoint].type == OPEN_ROUND_BRACKET)
		{
			scanPoint++;
		}
		std::vector<std::vector<tokenType>> MemoryModesWidths = {
			{REGISTER,CLOSE_ROUND_BRACKET,WIDTH_SPECIFIER},    
			{REGISTER, PLUS, REGISTER,CLOSE_ROUND_BRACKET,WIDTH_SPECIFIER}, 
			{IMMEDIATE_HEX,CLOSE_ROUND_BRACKET,WIDTH_SPECIFIER}, 
			{LABEL_REFERENCE,CLOSE_ROUND_BRACKET,WIDTH_SPECIFIER}, 
			{PC, PLUS, REGISTER,CLOSE_ROUND_BRACKET,WIDTH_SPECIFIER}, 
			{OPEN_SQUARE_BRACKET, REGISTER, PLUS, REGISTER, CLOSE_SQUARE_BRACKET,CLOSE_ROUND_BRACKET,WIDTH_SPECIFIER}, 
			{REGISTER,CLOSE_ROUND_BRACKET},
			{REGISTER, PLUS, REGISTER,CLOSE_ROUND_BRACKET},
			{IMMEDIATE_HEX,CLOSE_ROUND_BRACKET},
			{LABEL_REFERENCE,CLOSE_ROUND_BRACKET},
			{PC, PLUS, REGISTER,CLOSE_ROUND_BRACKET},
			{OPEN_SQUARE_BRACKET, REGISTER, PLUS, REGISTER, CLOSE_SQUARE_BRACKET,CLOSE_ROUND_BRACKET},
			{REGISTER},
			{REGISTER, PLUS, REGISTER},
			{IMMEDIATE_HEX},
			{LABEL_REFERENCE},
			{PC, PLUS, REGISTER},
			{OPEN_SQUARE_BRACKET, REGISTER, PLUS, REGISTER, CLOSE_SQUARE_BRACKET}
		};
		int matchCounter = 0;
		for (int i = 0; i < MemoryModesWidths.size(); i++)
		{
			if (MemoryModesWidths[i].size() > tokens.size() - scanPoint)
			{
				continue;
			}
			for (int j = 0; j < MemoryModesWidths[i].size(); j++)
			{
				
				if (tokens[scanPoint + j].type == MemoryModesWidths[i][j])
				{
					matchCounter++;
					if (matchCounter == MemoryModesWidths[i].size())
					{
						if (MemoryModesWidths[i][j] == WIDTH_SPECIFIER)
						{
							if (MemoryModesWidths[i][0] != PC && tokens[scanPoint + j].value == "(H16)")
							{
								std::cerr << "Error: This address mode does not support the (H16) access specifier." << std::endl;
								std::cerr << "On line " << lineNo + 1 << std::endl;
								return -1;
							}
						}
						scanPoint += matchCounter;
						if (tokens[scanPoint].type == CLOSE_SQUARE_BRACKET)
						{
							return scanPoint;
						}
						scanPoint-= matchCounter;
						break;
					}
				}
				else {
					matchCounter = 0;
					continue;
				}
			}
		}

		std::vector<std::vector<tokenType>> ExtraModes = {
		{REGISTER, PLUS, IMMEDIATE_HEX,CLOSE_ROUND_BRACKET},
		{REGISTER, PLUS, IMMEDIATE_DEC,CLOSE_ROUND_BRACKET},
		{REGISTER, PLUS, LABEL_REFERENCE,CLOSE_ROUND_BRACKET},
		{OPEN_SQUARE_BRACKET,REGISTER,CLOSE_SQUARE_BRACKET,PLUS,REGISTER,CLOSE_ROUND_BRACKET},
		{REGISTER,PLUS,EQUALS,REGISTER,CLOSE_ROUND_BRACKET},
		{REGISTER, PLUS, IMMEDIATE_HEX},
		{REGISTER, PLUS, IMMEDIATE_DEC},
		{REGISTER, PLUS, LABEL_REFERENCE},
		{OPEN_SQUARE_BRACKET,REGISTER,CLOSE_SQUARE_BRACKET,PLUS,REGISTER},
		{REGISTER,PLUS,EQUALS,REGISTER},
		};
		int matchCounter2 = 0;
		for (int i = 0; i < ExtraModes.size(); i++)
		{
			for (int j = 0; j < ExtraModes[i].size(); j++)
			{
				if (tokens[scanPoint + j].type == ExtraModes[i][j])
				{
					matchCounter2++;
					if (matchCounter2 == ExtraModes[i].size())
					{
						scanPoint += matchCounter2;
						if (tokens[scanPoint].type == CLOSE_SQUARE_BRACKET)
						{
							return scanPoint;
						}
						else {
							std::cerr << "Error: Incomplete memory expression. Memory Expressions need a closing square bracket." << std::endl;
							std::cerr << "On line " << lineNo + 1 << std::endl;
							return -1;
						}
					}

				}
				else if (tokens[scanPoint + j].type == WIDTH_SPECIFIER)
				{
					std::cerr << "Error: This address mode does not support width specifiers." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return -1;
				}
				else {
					matchCounter2 = 0;
					continue;
				}
			}
		}
		std::cerr << "Error: Address mode is not supported." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return -1;
	}
	if (instruction->encoding == 0x1A || instruction->encoding == 0x1F)
	{
		const std::vector<std::vector<tokenType>> BranchFormats = {
			{REGISTER},
			{IMMEDIATE_HEX},
			{LABEL_REFERENCE},
			{PC, PLUS, IMMEDIATE_HEX},
			{PC, PLUS, IMMEDIATE_DEC},
			{PC, MINUS, IMMEDIATE_HEX},
			{PC, MINUS, IMMEDIATE_DEC},
			{REGISTER,PLUS,REGISTER},
			{IMMEDIATE_HEX, PLUS, REGISTER},
			{LABEL_REFERENCE, PLUS, REGISTER},
			{OPEN_SQUARE_BRACKET, REGISTER, PLUS, REGISTER, CLOSE_SQUARE_BRACKET},
			{OPEN_SQUARE_BRACKET, IMMEDIATE_HEX, PLUS, REGISTER, CLOSE_SQUARE_BRACKET},
			{OPEN_SQUARE_BRACKET, LABEL_REFERENCE, PLUS, REGISTER, CLOSE_SQUARE_BRACKET},
			{OPEN_SQUARE_BRACKET, PC, PLUS, REGISTER, CLOSE_SQUARE_BRACKET},
			{OPEN_SQUARE_BRACKET, PC, PLUS, IMMEDIATE_HEX, PLUS, REGISTER,CLOSE_SQUARE_BRACKET},
			{OPEN_SQUARE_BRACKET, PC, PLUS, IMMEDIATE_DEC,PLUS, REGISTER,CLOSE_SQUARE_BRACKET },
			{OPEN_SQUARE_BRACKET,REGISTER,CLOSE_SQUARE_BRACKET,PLUS,REGISTER},
			{OPEN_SQUARE_BRACKET,IMMEDIATE_HEX,CLOSE_SQUARE_BRACKET,PLUS,REGISTER},
			{OPEN_SQUARE_BRACKET,LABEL_REFERENCE,CLOSE_SQUARE_BRACKET,PLUS,REGISTER },
			{OPEN_SQUARE_BRACKET, PC, CLOSE_SQUARE_BRACKET, PLUS, REGISTER},
			{OPEN_SQUARE_BRACKET, PC, PLUS, IMMEDIATE_HEX,CLOSE_SQUARE_BRACKET, PLUS, REGISTER},
			{OPEN_SQUARE_BRACKET, PC, PLUS, IMMEDIATE_DEC,CLOSE_SQUARE_BRACKET, PLUS, REGISTER},
		};
		bool sawPC = false;;
		try {
			for (int i = 0; i < BranchFormats.size(); i++)
			{
				int matchCounter = 0;
				for (int j = 0; j < BranchFormats[i].size(); j++)
				{
					if (tokens.at(scanPoint + j).type == BranchFormats[i][j])
					{
						matchCounter++;
						if (BranchFormats[i][j] == PC)
						{
							sawPC = true;
						}
						if (sawPC && (BranchFormats[i][j] == IMMEDIATE_HEX || BranchFormats[i][j]== IMMEDIATE_DEC))
						{
							int output = turnIntoBitpattern(tokens.at(scanPoint + j));
							if (output > 32767 || output < -32768)
							{
								std::cerr << "Error: Short pointers can only fit a signed int16 range! (+32,767 to -32,768)" << std::endl;
								std::cerr << "On line " << lineNo + 1 << std::endl;
								return -1;
							}
						}
						if (matchCounter == BranchFormats[i].size())
						{
							scanPoint += matchCounter;
							return scanPoint;
						}
					}
					else {
						matchCounter = 0;
						continue;
					}
				}
			}
		}
		catch (const std::out_of_range& e)
		{
			return 0;
		}
		std::cerr << "Error: Branch / Call mode is not supported." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return -1;
	}
	if (instruction->encoding == 0x35 || instruction->encoding == 0x36 || instruction->encoding == 0x37 || instruction->encoding == 0x3D)
	{
		const std::vector<std::vector<tokenType>> SimpleFormats = {
			{REGISTER},
			{IMMEDIATE_HEX},
			{LABEL_REFERENCE},
			{OPEN_ROUND_BRACKET,REGISTER,CLOSE_ROUND_BRACKET,WIDTH_SPECIFIER},
			{OPEN_ROUND_BRACKET,REGISTER,CLOSE_ROUND_BRACKET },
		};
		for (int i = 0; i < SimpleFormats.size(); i++)
		{
			int matchCounter = 0;
			for (int j = 0; j < SimpleFormats[i].size(); j++)
			{
				if (tokens[scanPoint + j].type == SimpleFormats[i][j])
				{
					matchCounter++;
					if (matchCounter == SimpleFormats[i].size())
					{
						if (SimpleFormats[i][j] == WIDTH_SPECIFIER)
						{
							if (tokens[scanPoint + j].value == "(H16)")
							{
								std::cerr << "Error: This address mode does not support the (H16) access specifier.\n Should you need it, use an LDM or STM instruction. (Those have the PC-relative address mode which supports (H16))." << std::endl;
								std::cerr << "On line " << lineNo + 1 << std::endl;
								return -1;
							}
						}
						scanPoint += matchCounter;
						return scanPoint;
					}
				}
				else {
					matchCounter = 0;
					continue;
				}
			}
		}
		std::cerr << "Error: Simple Memory Operands (Those outside STM,LDM,CAL,STJ), do not support this address mode." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return -1;
	}

	return 0;
}

// check that operand Y is valid
bool validateY(const std::vector<Token>& tokens, const Instruction* instruction, int startingPoint, bool allowMemory,bool needsY, uint64_t lineNo = 0)
{
	if (!needsY)
	{
		return false;
	}
	if (tokens.size() > startingPoint)
	{
		if(tokens[startingPoint].type == REGISTER)
		{
		
			if (tokens[startingPoint].type == WIDTH_SPECIFIER)
			{
				if (tokens.size() <= startingPoint + 1)
				{
					return false;
				}
				if (tokens[startingPoint + 1].type != COMMENT && tokens[startingPoint].type != REGISTER && (allowMemory && tokens[startingPoint].type == MEMORY_ADDRESS))
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects a Y operand, But found " << token_names.at(tokens[startingPoint + 2].type) << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
				if(tokens[startingPoint + 1].value == "(H16)")
				{
					std::cerr << "Error: It is illegal to have (H16) as a width specifier for source operands." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
			}
			else {
			
				if ( tokens[startingPoint].type != REGISTER && (allowMemory && tokens[startingPoint].type == MEMORY_ADDRESS))
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects a Y operand, but found " << token_names.at(tokens[startingPoint + 1].type) << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
			}

		}
		else if (tokens[startingPoint].type == MEMORY_ADDRESS)
		{
			if (allowMemory)
			{
				int result = validateMemoryExpression(instruction, tokens, startingPoint);
				if (result == -1)
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects a valid memory expression, but found: " << token_names.at(tokens.at(startingPoint).type) << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
				else {
					startingPoint += result;
					return true;
				}
			}
			else {
				std::cerr << "Error: The Opcode '" << instruction->opcode << "' does not support memory expressions." << std::endl;
				std::cerr << "On line " << lineNo + 1 << std::endl;
				return false;
			}
		}else if(tokens[startingPoint].type == IMMEDIATE_HEX || tokens[startingPoint].type == IMMEDIATE_DEC || tokens[startingPoint].type == LABEL_REFERENCE || tokens[startingPoint].type == IMMEDIATE_FLOAT)
		{
			if (tokens.size() <= startingPoint + 1)
			{
				//std::cerr <<"Error: Please put a comment after an immediate value or label reference as the rightmost operand. \n Perhaps use this to document which register represents what value for your program." << std::endl;
				//std::cerr << " Please do not ask why you have to do this. " << std::endl;
				//std::cerr << "On line " << lineNo + 1 << std::endl;
				return needsY;
			}
			if (tokens[startingPoint + 1].type == WIDTH_SPECIFIER)
			{
				std::cerr << "Error: Immediate values and labels cannot have a width specifier." << std::endl;
				std::cerr << "On line " << lineNo + 1 << std::endl;
				return false;
			}
		}else if (tokens[startingPoint].type == PC)
		{
			return false;
		}
		return true;
	}
	return false;
}
// check that operand X is valid
bool validateX(const std::vector<Token>& tokens, const Instruction* instruction, int startingPoint, bool allowMemory, uint64_t lineNo = 0)
{
	if (tokens.size() > startingPoint)
	{
		if (tokens.at(startingPoint).type == REGISTER)
		{
			bool noFurtherToken = false;
			if (tokens.size() <= startingPoint + 1)
			{
				noFurtherToken = true;
			}
			if (!noFurtherToken && tokens.at(startingPoint + 1).type == WIDTH_SPECIFIER)
			{
				if (tokens.at(startingPoint + 1).type != COMMENT && tokens.at(startingPoint).type != REGISTER)
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects an X operand, but found " << token_names.at(tokens.at(startingPoint + 2).type) <<"."<< std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
				if (tokens.at(startingPoint + 1).value == "(H16)")
				{
					std::cerr << "Error: It is illegal to have (H16) as a width specifier for source operands." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
					return false;
				}
			}
			else {
				
				if (tokens.at(startingPoint).type != REGISTER)
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects an X operand, but found " << token_names.at(tokens.at(startingPoint + 1).type) << "." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
			}
		}
		else if (tokens.at(startingPoint).type == IMMEDIATE_HEX || tokens.at(startingPoint).type == IMMEDIATE_DEC || tokens.at(startingPoint).type == LABEL_REFERENCE || tokens.at(startingPoint).type == IMMEDIATE_FLOAT)
		{
			if (tokens.size() <= startingPoint + 1)
			{
				return true;
			}
			if (tokens.at(startingPoint + 1).type == WIDTH_SPECIFIER)
			{
				std::cerr << "Error: Immediate values and label references cannot have a width specifier." << std::endl;
				std::cerr << "On line " << lineNo + 1 << std::endl;
				return false;
			}
		}
		else if (tokens.at(startingPoint).type == MEMORY_ADDRESS)
		{
			if (allowMemory)
			{
				int result = validateMemoryExpression(instruction, tokens, startingPoint);
				if (result == -1)
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects a valid memory expression, but found: " << token_names.at(tokens.at(startingPoint).type) <<"." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
					return false;
				}
				else {
					startingPoint += result;
					return true;
				}
			}
			else {
				std::cerr << "Error: The Opcode '" << instruction->opcode << "' does not support a memory operand as an X operand." << std::endl;
				std::cerr << "On line " << lineNo + 1 << std::endl;
				return false;
			}
		}
		else if (tokens.at(startingPoint).type == PC)
		{
			if ((instruction->encoding == 0x1A || instruction->encoding == 0x1F))
			{
				if (tokens.size() > startingPoint + 2)
				{
					if (tokens.at(startingPoint + 1).type == PLUS || tokens.at(startingPoint + 1).type == MINUS)
					{
						if (tokens.at(startingPoint + 2).type != IMMEDIATE_HEX && tokens.at(startingPoint + 2).type != IMMEDIATE_DEC)
						{
							std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects an immediate value after the PC offset, but found " << token_names.at(tokens.at(startingPoint + 2).type) << "." << std::endl;
							std::cerr << "On line " << lineNo + 1 << std::endl;
							return false;
						}
					}
				}
			}
			else {
				std::cerr << "Error: The Opcode '" << instruction->opcode << "' does not support the PC register as an operand. PC Operands are limited to specific opcodes. These are: STJ and CAL." << std::endl;
				std::cerr << "On line " << lineNo + 1 << std::endl;
				return false;
			}

		}
		return true;
	}
	return false;
}

// check that an opcode has a valid destination, X, Y combination.
bool validateSetup(const std::vector<Token>& tokens, const Instruction* instruction, int startingPoint, bool Dest, bool X, bool Y, bool specialDest = false, bool specialX = false, bool specialY = false, uint64_t lineNo = 0)
{
	if (Dest != validateDest(tokens, instruction, startingPoint, specialDest, lineNo, Dest))
	{
		return false;

	}
	else if (tokens.size() > startingPoint + 1)
	{
		startingPoint++;
	}
    if (startingPoint + 1 < tokens.size() && tokens[startingPoint + 1].type == WIDTH_SPECIFIER)
	{
		startingPoint++;
	}
	if (X != validateX(tokens, instruction, startingPoint, specialX,lineNo))
	{
		return false;
	}
	else if (tokens.size() > startingPoint + 1)
	{
		startingPoint++;
	}
	if (startingPoint + 1 < tokens.size() && tokens.at(startingPoint + 1).type == WIDTH_SPECIFIER)
	{
		startingPoint++;
	}
	if (Y != validateY(tokens, instruction, startingPoint, specialY, Y, lineNo))
	{
		return false;
	}
	return true;
 }
// validate a TABLE directive
stringResult validateDataTable(const std::vector<Token>& tokens, uint64_t lineNo = 0) {
	if (tokens.empty()) {
	///	std::cerr << "Error: No tokens to validate." << std::endl;
	//	std::cerr << "On line " << lineNo + 1 << std::endl;
		return STRING_NOT_FOUND;
	}
	bool hasConstantTableStart = false;
	if (tokens[0].type == LABELED_CONSTANT_DEFINE)
	{
		return STRING_NOT_FOUND;
	}
	if (tokens[0].type != DATA_TABLE && tokens[0].type != LABEL_DEFINE)
	{
		std::cerr << "Error: Data tables must start with a data table start token or a label definition." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return INVALID_STRING;
	}
	for (const auto& token : tokens) {
		if (token.type == DATA_TABLE && !hasConstantTableStart)
		{
			hasConstantTableStart = true;
		}
		else if (token.type == DATA_TABLE && hasConstantTableStart)
		{
			std::cerr << "Error: More than one data table per line, tables within tables, and tables with multiple start tokens are not allowed." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return INVALID_STRING;
		}
	}
	if (!hasConstantTableStart) {
		return STRING_NOT_FOUND;
	}
	bool encounteredStart = false;
	for (const auto& token : tokens)
	{
		if (encounteredStart)
		{
			if (token.type == LABELED_CONSTANT_DEFINE || token.type == MEMORY_ADDRESS || token.type == LABEL_DEFINE || token.type == COMMENT || token.type == JUMP_INSTRUCTION || token.type == OPCODE)
			{
				std::cerr << "Error: a " << token_names.at(token.type) << "is not permitted in a Data Table.";
				std::cerr << "On line " << lineNo + 1 << std::endl;
				return INVALID_STRING;
			}
			if (token.type == WIDTH_SPECIFIER || token.type == REGISTER)
			{
				std::cerr << "Error: a " << token_names.at(token.type) << "is not permitted in a Data Table.";
				std::cerr << "On line " << lineNo + 1 << std::endl;
				return INVALID_STRING;
			}
		}
		else if (token.type == DATA_TABLE && !encounteredStart)
		{
			encounteredStart = true;
		}
	}
	bool hasSquareBracketClose = false;
	bool hasSeenComment = false;
	for (int i = 0; i < tokens.size(); ++i) {
		if (tokens[i].type == CLOSE_SQUARE_BRACKET && hasSquareBracketClose) {
			std::cerr << "Error: Data Tables must have exactly one closing square bracket on the same line." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return INVALID_STRING;
		}
		if (i < tokens.size() && hasSquareBracketClose && !hasSeenComment)
		{
			std::cerr << "Error: Only comments are allowed after a data table end token on the same line." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return INVALID_STRING;
		}
		if (tokens[i].type == CLOSE_SQUARE_BRACKET && !hasSquareBracketClose) {
			hasSquareBracketClose = true;
		}
		
		if (tokens[i].type == COMMENT) {
			hasSeenComment = true;
		}
		
	}
	if (!hasSquareBracketClose) {
		std::cerr << "Error: Data tables must have a closing square bracket." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return INVALID_STRING;
	}
	return VALID_STRING;
}

std::map<std::string, uint32_t> defineTable;
// validate a define directive
stringResult validateLabeledConstantDefine(const std::vector<Token>& tokens, uint64_t lineNo = 0)
{
	if (tokens[0].type != LABELED_CONSTANT_DEFINE)
	{

		return STRING_NOT_FOUND;
	}
	if (tokens.size() < 4)
	{
		std::cerr << "Error: 'define' directives must have a 'define' directive token, a name,an equals sign, a value, and optionally a comment, in that order." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return INVALID_STRING;
	}
	if (tokens[1].type != LABEL_REFERENCE)
	{
		std::cerr << "Error: 'define' directives are not declared the same way as a label. A label is declared with label:. a 'define' directive is declared with: define name = value." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return INVALID_STRING;
	}
	if (tokens[2].type != EQUALS)
	{
		std::cerr << "Error: The name given to a constant must be followed with an Equals '='." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return INVALID_STRING;
	}
	if (tokens[3].type != IMMEDIATE_DEC && tokens[3].type != IMMEDIATE_HEX && tokens[3].type != IMMEDIATE_FLOAT)
	{
		std::cerr << "Error: A 'define' directive's value must be exactly one of: Immediate (Decimal), Immediate (Hex), Immediate (Float)" << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return INVALID_STRING;
	}
	if (tokens.size() > 4)
	{
		if (tokens[4].type != COMMENT)
		{
			std::cerr << "Error: A 'define' directive's value may only be followed with a comment (on the same line)."<<std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return INVALID_STRING;
		}
	}
	if (defineTable.find(tokens[1].value) != defineTable.end())
	{
		std::cerr << "Error: 'define' directives must not have duplicate names. Duplicate values, however, are allowed." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return INVALID_STRING;
	}
	else {
		defineTable[tokens[1].value]= turnIntoBitpattern(tokens[3]);
	}
	return VALID_STRING;
}
// ensure no invalid constructs make it to encoding
bool validateTokens(const std::vector<Token>& tokens, uint64_t lineNo = 0) {
	if (tokens.empty()) {
		return true;
	}
	// Validate the first token as an opcode
	if (tokens[0].type == COMMENT) {
		return true;
	}
	std::set<tokenType> validFirstTokens = { OPCODE, JUMP_INSTRUCTION, LABEL_DEFINE,DATA_TABLE, LABELED_CONSTANT_DEFINE };
	if (!validFirstTokens.contains(tokens[0].type)) {
		std::cerr << "Error: First token on a line must be one of: Opcode, Label Defintion, Constant Table,'define' directive, found a " << token_names.at(tokens[0].type) << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return false;
	}
	// Validate the rest of the tokens based on the opcode's expected operand group
	if (tokens[0].type == LABEL_DEFINE && tokens.size() < 2)
	{
		return true;
	}
	const Instruction* instruction = (tokens[0].type == LABEL_DEFINE) ? findInstruction(tokens[1].value) : (findInstruction(tokens[0].value));
	const int startingPoint = (tokens[0].type == LABEL_DEFINE) ? 2 : 1;
	if (tokens.size() > 1 && tokens[1].type == LABEL_DEFINE) {
		std::cerr << "Error: Only one label definition per line is allowed." << std::endl;
		std::cerr << "On line " << lineNo + 1 << std::endl;
		return false;
	} 
	if (instruction == nullptr)
	{
		instruction = (tokens[0].type == LABEL_DEFINE) ? findJump(tokens[1].value) : (findJump(tokens[0].value));
	}
	if (instruction == nullptr) {
		bool isTable = validateDataTable(tokens,lineNo) == VALID_STRING;
		bool isLCD = validateLabeledConstantDefine(tokens,lineNo) == VALID_STRING;
 		if (!isTable && !isLCD)
		{
			std::cerr << "Error: Unknown construct: '" << ((tokens[0].type == LABEL_DEFINE) ? tokens[1].value : tokens[0].value) << "'." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		return true;
	}
	switch (instruction->operandGroup) {
	case dxy:
		if (tokens.size() > startingPoint)
		{
			if (tokens[startingPoint].type != COMMENT)
			{
				if (tokens.size() - startingPoint == 1)
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects no operands, yet 1 was provided." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
				}
				else if (tokens.size() - startingPoint > 1)
				{
					std::cerr << "Error: The Opcode '" << instruction->opcode << "' expects no operands, yet " << tokens.size() - startingPoint << " were provided." << std::endl;
					std::cerr << "On line " << lineNo + 1 << std::endl;
				}
				return false;
			}
		}
		break;
	case Dxy:
		if (!validateSetup(tokens, instruction, startingPoint, true, false, false,instruction->specialDestination, instruction->specialX, instruction->specialY,lineNo))
		{
			std::cerr << "Error: Invalid operands for instruction '" << instruction->opcode << "'.(perhaps try putting a comment on the end of the line)" << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		break;
	case dXy:
		if (!validateSetup(tokens, instruction, startingPoint, false, true, false,instruction->specialDestination, instruction->specialX, instruction->specialY,lineNo))
		{
			std::cerr << "Error: Invalid operands for instruction '" << instruction->opcode << "'. (perhaps try putting a comment on the end of the line)" << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		break;
	case DXy:
		if (!validateSetup(tokens, instruction, startingPoint, true, true, false,instruction->specialDestination, instruction->specialX, instruction->specialY,lineNo))
		{
			std::cerr << "Error: Invalid operands for instruction '" << instruction->opcode << "'." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		break;
	case dxY:
		if (!validateSetup(tokens, instruction, startingPoint, false, false, true,instruction->specialDestination, instruction->specialX, instruction->specialY,lineNo))
		{
			std::cerr << "Error: Invalid operands for instruction '" << instruction->opcode << "'.(perhaps try putting a comment on the end of the line)" << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		break;
	case DxY:
		if (!validateSetup(tokens, instruction, startingPoint, true, false, true,instruction->specialDestination, instruction->specialX, instruction->specialY,lineNo))
		{

			std::cerr << "Error: Invalid operands for instruction '" << instruction->opcode << "'." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		break;
	case dXY:
		if (!validateSetup(tokens, instruction, startingPoint, false, true, true,instruction->specialDestination, instruction->specialX, instruction->specialY,lineNo))
		{
			std::cerr << "Error: Invalid operands for instruction '" << instruction->opcode << "'." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		break;
	case DXY:
		if (!validateSetup(tokens, instruction, startingPoint, true, true, true,instruction->specialDestination, instruction->specialX, instruction->specialY,lineNo))
		{
			std::cerr << "Error: Invalid operands for instruction '" << instruction->opcode << "'." << std::endl;
			std::cerr << "On line " << lineNo + 1 << std::endl;
			return false;
		}
		break;
	}
	
		// Further validation logic can be added here based on the instruction's operand group
		return true;
}
std::map<std::string, uint64_t> symbolTable;
// make the symbol table
bool computeSymbolTable(std::vector<std::vector<Token>>& sourceTokens)
{
	uint64_t addressCounter = 0;
	std::vector<std::string> labelReferences;
	std::vector<int> lineNumbers;
	bool hadError = false;
	bool hasSeenSTJ = false;
	int warnCounter = 0;
	int warnCounterMax = 50;
	bool hasSeenHLT = false;
	for (int i = 0; i < sourceTokens.size(); i++)
	{
		bool isInTable = false;
		bool allowImmediates = true;
		
		for (int j = 0; j < sourceTokens[i].size(); j++)
		{

			tokenType Type = sourceTokens[i][j].type;
			std::string Value = sourceTokens[i][j].value;


			if (Type == OPCODE || Type == JUMP_INSTRUCTION || Type == IMMEDIATE_FLOAT)
			{
				if (Type == OPCODE && Value == "STJ")
				{
					hasSeenSTJ = true;
					warnCounter = warnCounterMax;
				}
				if (hasSeenSTJ && Type == OPCODE)
				{
					warnCounter--;
				}
				if (!hasSeenSTJ && Type == JUMP_INSTRUCTION)
				{
					std::cout << "Warning: Jump instructions need a STJ instruction at some point before them (Not Necessarily Immediately). If you don't do this, you're likely to branch someplace unexpected." << std::endl;
					std::cout << "Note: This only applies to jump instructions. This does not apply to CAL, RET, CMS or BRK." << std::endl;
					std::cout << "On line " << i + 1 << std::endl;
				}
				if (hasSeenSTJ && Type == JUMP_INSTRUCTION)
				{
					warnCounter = warnCounterMax;
				}
				if (warnCounter < 1 && hasSeenSTJ)
				{
					std::cout << "Warning: You have a jump instruction more than " << warnCounterMax << " lines after the last STJ instruction. Just beware of what you're doing." << std::endl;
					std::cout << "On line " << i + 1 << std::endl;
					warnCounter = warnCounterMax;
				}
				if (hasSeenSTJ && warnCounter == warnCounterMax - 1)
				{
					if (Value == "CAL" || Value == "RET" || Value == "CMS" || Value == "BRK")
					{
						std::cout << "Note: A STJ is not needed for this instruction. Please don't use a STJ before it." << std::endl;
						std::cout << "On line " << i + 1 << std::endl;
					}
					warnCounter = warnCounterMax;
				}
				addressCounter++;
				allowImmediates = true;
			}
			if (allowImmediates)
			{
				if (Type == IMMEDIATE_HEX || Type == IMMEDIATE_DEC)
				{
					addressCounter++;
				}
				
			}

			if (Type == PC)
			{
				allowImmediates = false;
			}
			if (Type == PACKED_STRING)
			{
				addressCounter += (Value.length() - 3) / 4;
				if ((Value.length() - 3) % 4 == 0)
				{
					// add a null terminator if the string length is a multiple of 4.
					addressCounter++;
				}
			}
			if (Type == STRING)
			{
				addressCounter += (Value.length() - 1) * 4;
			}
			if (Type == DATA_TABLE)
			{
				isInTable = true;
			}
			if (isInTable && Type != IMMEDIATE_FLOAT)
			{
				addressCounter++;
			}
			if (isInTable && Type == CLOSE_SQUARE_BRACKET)
			{
				isInTable = false;
			}
			if (Type == LABEL_DEFINE)
			{
				std::string labelName = Value.substr(0, Value.find(':'));
				if (symbolTable.find(labelName) != symbolTable.end())
				{
					std::cerr << "Error: Duplicate label definitions are not allowed." << std::endl;
					std::cerr << "On line: " << i + 1 << std::endl;
					hadError = true;
				}
				else if(defineTable.find(labelName) != defineTable.end() ){
					std::cerr << "Error: Labels and 'define' directives must not have the same names." << std::endl;
					std::cerr << "On line: " << i + 1 << std::endl;
					hadError = true;
				}
				else {
					symbolTable[labelName] = addressCounter;
				}
			}
			if (Type == LABEL_REFERENCE)
			{
				addressCounter++;
				if (sourceTokens[i][0].type != LABELED_CONSTANT_DEFINE && defineTable.find(Value) == defineTable.end())
				{
					labelReferences.push_back(Value);
					lineNumbers.push_back(i);
					addressCounter--;
				}
				
			}
			if (hasSeenHLT)
			{
				std::cerr << "Error: Instructions must not continue after the HLT instruction." << std::endl;
				std::cerr << "On line: " << i + 1 << std::endl;
				hadError = true;
			}
			if (Type == OPCODE && Value == "HLT")
			{
				hasSeenHLT = true;
			}
			
		}
		
	}
	if (!hasSeenHLT)
	{
		std::cout << "Warning: Searched program for a HLT instruction. Did not find a HLT instruction. Remember to have a HLT instruction at the end of the program." << std::endl;
	}
	std::set<std::string> usedLabels;
	for(int l = 0; l < labelReferences.size(); l++)
	{
		if (symbolTable.find(labelReferences[l]) == symbolTable.end())
		{
			std::cerr << "Error: Found a label reference with no matching definition. Label references must have a matching definition elsewhere in the code." << std::endl;
			std::cerr << "On line: " << lineNumbers[l] + 1 << std::endl;
			hadError = true;
		}
		else {
			usedLabels.insert(labelReferences[l]);
		}
	}
	for (auto& label : symbolTable)
	{
		if (usedLabels.find(label.first) == usedLabels.end())
		{
			std::cout << "Warning: Label " << label.first << " defined, but never referenced. Please avoid dead code." << std::endl;
		}
	}

	return !hadError;
}
// turn a value into a bunch of bytes
void bytify(std::vector<Token>& line, int indexOfImm, std::vector<unsigned char>& result)
{
	uint32_t mask = 4;
	for (int j = mask - 1; j >= 0; --j)
	{
		uint32_t imm2 = turnIntoBitpattern(line[indexOfImm]);
		if (mask == 0)
		{
			break;
		}
		result.push_back(static_cast<unsigned char>((imm2 >> (j*8)) & 0xFF));
	}
}
// turn a value into a bunch of bytes
void bytify(std::vector<Token>& line, std::vector<unsigned char>& result, uint32_t value, bool forceNarrow = false)
{
	uint32_t mask = (forceNarrow) ? 2 : 4;
	for (int j = mask - 1; j >= 0; --j)
	{
		result.push_back(static_cast<unsigned char>((value >> (j *8)) & 0xFF ));
	}
}
bool resetStatics = false; 
// encode STJ and CAL
void handleBranch(std::vector<Token>& line, std::vector<unsigned char>& result, tokenType Type, int i, bool isSTJ, std::string Value)
{
	static int shortPointerCounter = 0;
	static bool foundPC = false;
	static bool foundImm = false;
	static bool foundMemory = false;
	static bool foundIndirection = false;
	static bool isLabelReference = false;
	static bool isShortPointer = false;
	static int indexOfClosingBracket = 0;
	static int indexOfImm = 0;
	static int indexOfPlus = 0;
	static std::vector<int> registerIndices = {};
	static int mode = 0;
	// we don't bother validating this ourselves because validateMemoryExpression() does it for us. 
	if (Type == PC)
	{
		shortPointerCounter++;
		foundPC = true;
	}
	if (Type == PLUS)
	{
		shortPointerCounter++;
		indexOfPlus = i;
	}
	if (Type == MEMORY_ADDRESS)
	{
		foundMemory = true;
	}
	if (Type == OPEN_SQUARE_BRACKET)
	{
		foundIndirection = true;
	}
	if (Type == CLOSE_SQUARE_BRACKET && i < line.size() - 1)
	{
		indexOfClosingBracket = i;
	}
	if (Type == IMMEDIATE_DEC || Type == IMMEDIATE_HEX)
	{
		shortPointerCounter++;
		foundImm = true;
		indexOfImm = i;
	}
	if (Type == REGISTER)
	{
		registerIndices.push_back(i);
	}
	if (Type == LABEL_REFERENCE)
	{
		foundImm = true;
		indexOfImm = i;
		isLabelReference = true;
	}
	if (shortPointerCounter == 3)
	{
		mode = 0xC0; // short pointer PC + 1
		isShortPointer = true;
	}
	else if (foundPC && !foundImm)
	{
		mode = 0x80; // PC PC
	}
	else if ((foundImm && !foundPC))
	{
		mode = 0x40; // immediate 0xAAAAA
	}
	if (registerIndices.size() == 0)
	{
		registerIndices.push_back(0);
	}
	if (foundMemory)
	{
		if (!foundIndirection)
		{
			mode |= 0x10; // Pointer, Indexed: M$[X + Rii]
		}
		else if (indexOfPlus < indexOfClosingBracket)
		{
			mode |= 0x20; // Indirect Indexed: M$[[X] + Rii]
		}
		else if (indexOfPlus > indexOfClosingBracket)
		{
			mode |= 0x30; // Indexed Indirect: M$[[X + Rii]]
		}
	}
	if (registerIndices.size() > 0)
	{
		int firstRegister = turnIntoBitpattern(line[registerIndices[0]]);
		int valueToAddToBase = (firstRegister & 0x30) >> 4;
		if (isSTJ)
		{
			result.push_back(static_cast<unsigned char>(0x1A + valueToAddToBase));
		}
		else {
			result.push_back(static_cast<unsigned char>(0x1F + valueToAddToBase));
		}
		if ((mode & 0xC0) != 0xC0)
		{
			result.push_back(static_cast<unsigned char>(mode | (firstRegister & 0xF)));
			if (registerIndices.size() > 1)
			{
				result.push_back(static_cast<unsigned char>(turnIntoBitpattern(line[registerIndices[1]]) & 0x3F));
				result.push_back(static_cast<unsigned char>(0x00));
			}
			else
			{
				result.push_back(static_cast<unsigned char>(0x00));
				result.push_back(static_cast<unsigned char>(0x00));
			}
		}
		else {
			if (isShortPointer && (foundImm && !isLabelReference))
			{
				int immediate = turnIntoBitpattern(line[indexOfImm]);
				unsigned char immHi = (immediate & 0xFF00) >> 8;
				unsigned char immLo = immediate & 0xFF;
				result.push_back(immHi);
				result.push_back(immLo);
			}
			else {
				if (foundImm && !isLabelReference)
				{
					bytify(line,indexOfImm, result);

				}if (foundImm && isLabelReference)
				{
					uint32_t address = symbolTable.at(Value) & 0xFFFFFFFF;
					bytify(line, result, address);
				}
			}
		}

	}
	if (resetStatics)
	{
		 shortPointerCounter = 0;
		foundPC = false;
	    foundImm = false;
		foundMemory = false;
	    foundIndirection = false;
		 isLabelReference = false;
		 isShortPointer = false;
		 indexOfClosingBracket = 0;
		 indexOfImm = 0;
		 indexOfPlus = 0;
		 registerIndices = {};
		 mode = 0;
	}
}
// encode a memory expression
bool handleMemory(std::vector<Token>& line, std::vector<unsigned char>& result, tokenType Type, int i, bool isLDM, std::string Value)
{
	static int startingPoint = 0;
	static bool foundMemStart = false;
	static int bouncebackCounter = 0;
	static bool isBounceback = false;
	static Token DstReg = Token{};
	static Token DstWidth = Token{};
	static bool explicitWidth = false;
	static bool hasRegister = false;
	if (resetStatics)
	{
		startingPoint = 0;
		foundMemStart = false;
		bouncebackCounter = 0;
		isBounceback = false;
		DstReg = Token{};
		DstWidth = Token{};
		 explicitWidth = false;
		 hasRegister = false;
	}
	if (!foundMemStart)
	{
		if (Type == MEMORY_ADDRESS)
		{
			foundMemStart = true;
			startingPoint = i;
		}
		if (isLDM && Type == REGISTER)
		{
			DstReg = line[i];
			hasRegister = true;
		}
		if (isLDM && Type == WIDTH_SPECIFIER)
		{
			DstWidth = line[i];
			explicitWidth = true;
		}


	}
	if (!explicitWidth && hasRegister)
	{
		DstWidth = Token{ WIDTH_SPECIFIER,"(W32)" };
		explicitWidth = true;
	}
	else {
		static int bouncebackRegister = 0;
		if (Type == BOUNCEBACK_MODE || Type == OPEN_ROUND_BRACKET || Type == REGISTER || Type == CLOSE_ROUND_BRACKET ||Type == COLON)
		{
			bouncebackCounter++;
		}
		if (Type == REGISTER && bouncebackCounter == 3)
		{
			bouncebackRegister = turnIntoBitpattern(line[i]) & 0x3F;
		}
		if (bouncebackCounter == 5)
		{
			startingPoint += 5;
			isBounceback = true;
		}
		static int mode = 0;
		static int indexOfPlus = 0;
		static int indexOfSquare = 0;
		static bool hasSeenFirstRegister = false;
		static bool hasSeenSecondRegister = false;
		static bool isLabel = false;
		static int indexOfImm = 0;
		static std::vector<int> registerIndices;
		if (resetStatics)
		{
			 mode = 0;
			 indexOfPlus = 0;
			 indexOfSquare = 0;
			hasSeenFirstRegister = false;
			hasSeenSecondRegister = false;
			isLabel = false;
		    indexOfImm = 0;
			registerIndices = {};
		}
		if (i > startingPoint)
		{
			if (Type == REGISTER && !hasSeenSecondRegister && hasSeenFirstRegister)
			{
				hasSeenSecondRegister = true;
				registerIndices.push_back(i);
			}
			if (Type == REGISTER && !hasSeenFirstRegister)
			{
				registerIndices.push_back(i);
				hasSeenFirstRegister = true;
			}

			if (Type == PC)
			{
				mode = 0x8; //PC - indexed
			}
			static uint32_t encodedValue = 0;
			static bool assigned = false;
			if (Type == IMMEDIATE_HEX || Type == LABEL_REFERENCE || Type == IMMEDIATE_DEC)
			{
				if (!hasSeenFirstRegister)
				{
					mode = 0x4; // immediate
				}
				else {
					mode = 0x7;
				}
				if (Type == IMMEDIATE_HEX || Type == IMMEDIATE_DEC)
				{
					encodedValue = turnIntoBitpattern(line[i]);
					assigned = true;
				}
				indexOfImm = i;
				if (Type == LABEL_REFERENCE)
				{
					isLabel = true;
					if (defineTable.find(Value) != defineTable.end())
					{
						encodedValue = defineTable.at(Value);
					}
					if (symbolTable.find(Value) != symbolTable.end())
					{
						encodedValue = static_cast<uint32_t>(symbolTable.at(Value) & 0xFFFF'FFFF);
					}
					assigned = true;
				}
			}
			if (Type == OPEN_SQUARE_BRACKET)
			{
				mode = 0xC; // indexed indirect
			}
			if (Type == CLOSE_SQUARE_BRACKET && i < line.size() - 1)
			{
				indexOfSquare = i;
			}
			if (Type == PLUS)
			{
				indexOfSquare = i;
			}
			if (indexOfSquare < indexOfPlus && mode == 0xC)
			{
				mode = 0xF; // indirect indexed
			}
			if (Type == EQUALS)
			{
				mode = 0x3;
			}
			if (Type == WIDTH_SPECIFIER && (mode & 3) == 0)
			{
				mode |= turnIntoBitpattern(line[i]);
			}
			int RegA = 0;
			int RegB = 0;
			if (hasSeenFirstRegister)
			{
				RegA = turnIntoBitpattern(line[registerIndices[0]]) & 0x3F;
			}
			if (hasSeenSecondRegister)
			{
				RegB = turnIntoBitpattern(line[registerIndices[1]]) & 0x3F;
			}
			int modeHi = (mode & 0xC) >> 2;
			int modeLo = (mode & 0x3);
			unsigned char op = 0;
			if (i > line.size() - 2)
			{
				if (isBounceback)
				{
					if (isLDM)
					{
						op = 0x40;
					}
					else {
						op = 0x80;
					}
					op |= bouncebackRegister;
				}
				else {
					op = (isLDM) ? 0x18 : 0x19;
				}
				result.push_back(op);
				int width = turnIntoBitpattern(DstWidth);
				int reg = turnIntoBitpattern(DstReg);
				width <<= 6;
				reg |= width;

				int finalMode = 0;
				/*
				desired bitpattern:
				FEDCBA9876543210
				MMBBBBBBAAIIIIII
				*/
				finalMode |= modeHi;
				finalMode <<= 6;
				finalMode |= RegA;
				finalMode << 2;
				finalMode |= modeLo;
				finalMode << 6;
				finalMode |= RegB;
				if (!isLDM)
				{
					bytify(line, result, finalMode,true);
					result.push_back(reg);
					if (assigned)
					{
						bytify(line, result, encodedValue, false);
					}
					return false;
				}
				else {
					result.push_back(reg);
					bytify(line, result, finalMode,true);
					if (assigned)
					{
						bytify(line, result, encodedValue, false);
					}
					return false;
				}
			}
		}

	}
	return true; 
}
// reset all the statics
void resetEncoder()
{
	resetStatics = true;
	std::string memoryResetString = "LDM R00, M$[R01] ;synthetic input for the purposes of resetting handleMemory()'s statics.";
    std::vector<Token> memoryResetTokens = tokenizeLine(memoryResetString, -1);
	std::string branchResetString = "STJ PC ;synthetic input for the purposes of resetting handleBranch()'s statics.";
	std::vector<Token> branchResetTokens = tokenizeLine(branchResetString, -1);
	std::vector<unsigned char> resetOut;
	for (int i = 0; i < memoryResetTokens.size(); i++)
	{

		handleMemory(memoryResetTokens, resetOut,memoryResetTokens[i].type, i, true, memoryResetTokens[i].value);
	}
	for (int i = 0; i < branchResetTokens.size(); i++)
	{
		handleBranch(branchResetTokens, resetOut, branchResetTokens[i].type, i, true, branchResetTokens[i].value);
	}
	resetStatics = false;

}
// turn a line into machine code
std::vector<unsigned char> encodeLine(std::vector<Token>& line)
{
	resetEncoder();
	std::vector<unsigned char> result;
	bool isInMem = false;
	bool isSTJ = false;
	bool isLDM = false;
	bool isInBranch = false;
	bool specialJumpOperand = false;
	bool isEAMSET = false;
	bool hasOpcode = false;
	bool immFound = false;
	std::vector<int> indicesOfImms;
	for (int i = 0; i < line.size(); i++)
	{
		tokenType Type = line[i].type;
		std::string Value = line[i].value;

		if (Type == JUMP_INSTRUCTION || Type == OPCODE)
		{
			if (Type == JUMP_INSTRUCTION)
			{
				if (!specialJumpOperand)
				{
					result.push_back(static_cast<unsigned char>(0x1E));
				}
				const Instruction* enc = findJump(Value);
				result.push_back(enc->encoding);
				hasOpcode = true;
			}
			else if (Type == OPCODE)
			{
				if (Value == "LDM" || Value == "STM")
				{
					isInMem = true;
				}
				if (Value == "LDM")
				{
					isLDM = true;
				}
				if (Value == "CAL" || Value == "STJ")
				{
					isInBranch = true;
				}
				if (Value == "STJ")
				{
					isSTJ = true;
				}
				if (!isInMem && !isInBranch)
				{

					const Instruction* instr = findInstruction(Value);
					result.push_back(static_cast<unsigned char>(instr->encoding));
				}
				if (Value == "BRK" || Value == "CMS")
				{
					specialJumpOperand = true;
				}
				if (Value == "EAM.SET")
				{
					isEAMSET = true;
				}
				hasOpcode = true;
			}
			
			
		}
		bool out = false;
	
		if (isInBranch)
		{
		handleBranch(line, result, Type, i, isSTJ, Value);	
		}
		if (isInMem) // look for i == 7
		{
		 handleMemory(line, result, Type, i, isLDM, Value);
		}
		
		int id = 0;
		if (!isInBranch && !isInMem)
		{
			if (Type == WIDTH_SPECIFIER)
			{
				id = (turnIntoBitpattern(line[i]) << 6);
				immFound = false;
			}
			if (Type == REGISTER)
			{
				id |= (turnIntoBitpattern(line[i]));
				result.push_back(static_cast<unsigned char>(id));
				immFound = false; 
			}
			if ((Type == IMMEDIATE_DEC || Type == IMMEDIATE_FLOAT || Type == IMMEDIATE_HEX || Type == LABEL_REFERENCE) && hasOpcode)
			{
				result.push_back(static_cast<unsigned char>(0xC0));
				indicesOfImms.push_back(i);
				immFound = !immFound;
			}
		}
		if (Type == LABEL_REFERENCE)
		{
			if (indicesOfImms.size() == 0)
			{
				if (defineTable.find(Value) != defineTable.end())
				{
					bytify(line, result, defineTable.at(Value));
				}
				if (symbolTable.find(Value) != symbolTable.end())
				{
					if (isEAMSET)
					{
						bytify(line, result, static_cast<uint32_t>(symbolTable.at(Value) & 0xFFFF'FFFF'0000'0000 >> 32));
					}
					else {
						bytify(line, result, static_cast<uint32_t>(symbolTable.at(Value) & 0xFFFF'FFFF));
					}
				}
			}
			else
			{
				if (!immFound)
				{

					for (int k = 0; k < indicesOfImms.size(); k++)
					{
						std::string ghostOfValue = line[indicesOfImms[k]].value;
						if (defineTable.find(ghostOfValue) != defineTable.end())
						{
							bytify(line, result, defineTable.at(ghostOfValue));
						}
						if (symbolTable.find(ghostOfValue) != symbolTable.end())
						{
							if (isEAMSET)
							{
								bytify(line, result, static_cast<uint32_t>((symbolTable.at(ghostOfValue) & 0xFFFF'FFFF'0000'0000 )>> 32));
							}
							else {
								bytify(line, result, static_cast<uint32_t>(symbolTable.at(ghostOfValue) & 0xFFFF'FFFF));
							}
						}
					}
				}
			}
			
		}
		if ((!isInMem && !isInBranch))
		{
			if (indicesOfImms.size() == 0 && (Type == IMMEDIATE_DEC || Type == IMMEDIATE_HEX || Type == IMMEDIATE_FLOAT))
			{
				uint32_t pattern = turnIntoBitpattern(line[i]);
				bytify(line, result, pattern);
			}
			else {
				if (!immFound)
				{
					for (int k = 0; k < indicesOfImms.size(); k++)
					{
						bytify(line, result, turnIntoBitpattern(line[indicesOfImms[k]]));
					}
				}
			}
		}
		if (Type == STRING)
		{
			for (int c = 1; c < Value.size() - 1; c++)
			{
				result.push_back('\0');
				result.push_back('\0');
				result.push_back('\0');
				result.push_back(Value[c]);
			
			}
			result.push_back('\0');
			result.push_back('\0');
			result.push_back('\0');
			result.push_back('\0');
		}
		if (Type == PACKED_STRING)
		{
			for (int c = 2; c < Value.size() - 1; c++)
			{
				result.push_back(Value[c]);
			}
			if (Value.size() % 4 != 0)
			{
				for (int ii = 0; ii < Value.size() % 4; ii++)
				{
					result.push_back('\0');
				}
			}
			else {
				result.push_back('\0');
				result.push_back('\0');
				result.push_back('\0');
				result.push_back('\0');
			}
		}
		
	}
	return result;
}
// assemble a file
void processFile(const std::string& filename, const std::string& output = "NONE.txt")
{
	std::ifstream file(filename);
	if (!file.is_open()) {
		std::cerr << "Error: Could not open file " << filename << std::endl;
		return;
	}
	std::string line;
	int lineNo = 0;
	bool justStop = false;
	std::vector<std::vector<Token>> all_lines;
	while (std::getline(file, line)) {
		// Process each line of the file
		std::vector<Token> T = tokenizeLine(line);
		bool isValid = validateTokens(T, lineNo++);
		if (!justStop)
		{
			if (isValid)
			{
				all_lines.push_back(T);
			}
			else {
				justStop = true;
			}
		} 
	}
	if (!justStop)
	{
		if (!computeSymbolTable(all_lines))
		{
			std::cerr << "SymbolTable" << std::endl;
			return;
		}
		//std::ofstream file_out(output);
		for (auto d : defineTable)
		{
			std::cout<< d.first << ":" << std::hex << d.second << std::endl;
 		}
		for (auto s : symbolTable)
		{
			std::cout << s.first << ":" << std::hex << s.second << std::endl;
		}
		std::vector<unsigned char> machineCode;
		for (auto& v : all_lines)
		{
			std::vector<unsigned char> encoded = encodeLine(v);
			machineCode.insert(
				machineCode.end(),
				encoded.begin(),
				encoded.end()
			);
		}
		ObjectFile::Object obj;
		obj.formatVersion = 1;
		obj.architectureId = 1;
		obj.architectureRevision = 9;
		obj.entryPoint = 0;

		obj.image = std::move(machineCode);
		obj.symbols = symbolTable;
		obj.defines = defineTable;

			if (!ObjectFile::serialize(obj, output))
			{
				std::cerr << "Error: Failed to write object file."
					<< std::endl;
				return;
			}
	}
	file.close();
}

int main()
{
	std::cout << "Welcome to RR32X Mk.9 Developer's Command-line Utility. \n" << std::endl;
	std::cout << "Hint: If you see a On Line X, for your convenience, those numbers start at 1." << std::endl;
	std::cout << "Hint: use 'help' to see what this tool can do." << std::endl;
	/* For initial testing, A test line will be used to test how lines shall be processed. This will be replaced with a file input later on.
	* NOTE TO FUTURE SELF: REPLACE THE TEST LINE WITH FILE INPUT WHEN READY TO IMPLEMENT FILE INPUT FUNCTIONALITY.*/
	while (true)
	{
		std::string command;
		std::cout << "Enter a command: ";
		std::getline(std::cin, command);
		if (command == "encode_line")
		{
			std::string input;
			std::cout << "Enter the line to validate: ";
			std::getline(std::cin, input);
			std::string testLine = input;
			std::vector<Token> tokens = tokenizeLine(testLine);
			bool isValid = validateTokens(tokens, 0);
			if (isValid)
			{
				std::cout << "Line is valid!" << std::endl;

				std::vector<unsigned char> LN = encodeLine(tokens);
				std::cout<<"Ascii:";
				for (auto l : LN)
				{
					std::cout << l;
				}
				std::cout<<std::endl;
				std::cout << "Hex: ";
				for (auto l : LN)
				{
					printf("%2X,", l);
				}

			}
			else {
				std::cout << "Line is not valid! see Above." << std::endl;
			}
			std::cout << std::endl;
		}
		else if (command == "validate_line")
		{
			std::string input;
			std::cout << "Enter the line to validate: ";
			std::getline(std::cin, input);
			std::string testLine = input;
			std::vector<Token> tokens = tokenizeLine(testLine);
			bool isValid = validateTokens(tokens, 0);
			if (isValid)
			{
				std::cout << "Line is valid!" << std::endl;
			}
			else {
				std::cout << "Line not valid. See above." << std::endl;
			}
		}
		
		else if (command == "assemble_file")
		{
			std::string filename;
			std::string outputName;
			std::cout << "Enter the filepath to the file you wish to assemble: ";
			std::cin >> filename;
			std::cout << "Enter the name of the output file: ";
			std::cin >> outputName;
			processFile(filename,outputName);
			std::cout << std::endl;
		}else if (command == "help")
		{
			std::cout << "All known commands and what they do:" << std::endl;
			std::cout << "encode_line  Encodes and validates one line of assembly. Will show errors if not valid, and ascii/hex encoding if it is." << std::endl;
			std::cout << "validate_line Validates one line of assembly without encoding it. Will show errors if not valid. " << std::endl;
			std::cout << "exit_program  exits this program" << std::endl;
			std::cout << "assemble_file  enter a filename to assemble a whole file" << std::endl;
			std::cout << "help  shows this list" << std::endl;
			std::cout << std::endl;
		}
		else if (command == "exit_program")
		{
			std::cout << "Exiting program. CYA!" << std::endl;
			std::cout << std::endl;
			break;
		}
		else {
			std::cout << "Unknown command. Type 'help' for a list of commands." << std::endl;
			std::cout << std::endl;
		}

	}
	return 0;
}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
