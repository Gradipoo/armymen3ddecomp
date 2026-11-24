/* Context for m2c. One copy of the integer types, the platform calls,
   and the structs drafts were treating as void.
   m2c rejects include guards, so this file has none. */

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;

/* 0x80059b2c reads these bytes. 0x62 0x6B is "bk" and 0x3A is ':'. */
typedef struct BkName {
    char unk0;
    char unk1;
    char unk2;
    char unk3;
    char unk4;
} BkName;

s32 func_80059B2C(BkName *arg0, s32 *arg1);

typedef struct CdInitBlock {
    u32 word0;
    u32 status;
    u32 hook8;
    u32 data_hook;
    u32 ready_hook;
} CdInitBlock;

typedef struct CdFileRec {
    u32 extent;
    u32 size;
    u32 name;
} CdFileRec;

typedef struct CdFileState {
    u32 base;
    u32 flags;
    u32 slot48;
    u32 slot4c;
    u32 cursor;
    u32 end;
} CdFileState;
