#ifndef AM3D_PLATFORM_API_H
#define AM3D_PLATFORM_API_H

#include <stddef.h>
#include <stdint.h>

/* Signatures for library calls made by the stage-1 list.
   Names come from tools/sdk_names.txt. The four CD-related platform
   calls are resolve_read, track_list, play_track, and stop_track.
   Bodies for a compile check live in platform_stubs.c. Those stubs
   are not replay stand-ins. */

typedef struct {
    uint8_t minute;
    uint8_t second;
    uint8_t sector;
    uint8_t track;
} CdlLOC;

typedef struct {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
} Rect;

int32_t VSync(int32_t mode);
int32_t MemCardSync(int32_t mode, int32_t *cmds, int32_t *result);
void MemCardCallback(void (*func)(void));
int32_t MemCardExist(int32_t channel);
int32_t MemCardAccept(int32_t channel);

void *memset(void *dst, int fill, size_t length);
int toupper(int ch);
int tolower(int ch);
char *strcat(char *dst, const char *src);
char *strcpy(char *dst, const char *src);
size_t strlen(const char *src);
int sprintf(char *dst, const char *fmt, ...);

void EnterCriticalSection(void);
void ExitCriticalSection(void);
int32_t SetRCnt(uint32_t spec, uint16_t target, int32_t mode);
int32_t GetRCnt(uint32_t spec);
int32_t StartRCnt(uint32_t spec);
int32_t StopRCnt(uint32_t spec);
int32_t ResetRCnt(uint32_t spec);

int32_t CdInit(void);
int32_t CdGetToc(CdlLOC *toc);
int32_t CdControl(uint8_t com, uint8_t *param, uint8_t *result);
int32_t CdControlB(uint8_t com, uint8_t *param, uint8_t *result);
int32_t CdGetSector(void *dest, int32_t words);
void (*CdSyncCallback(void (*func)(uint8_t, uint8_t)))(uint8_t, uint8_t);
void (*CdReadyCallback(void (*func)(int32_t, uint8_t *)))(int32_t, uint8_t *);
void (*CdDataCallback(void (*func)(void)))(void);
int32_t CdPosToInt(const CdlLOC *loc);
void CdIntToPos(int32_t sector, CdlLOC *loc);
int32_t CdRead(int32_t sectors, uint32_t *dest, int32_t mode);
int32_t CdReadSync(int32_t mode, uint8_t *result);
int32_t CdDiskReady(int32_t mode);

int32_t ResetGraph(int32_t mode);
int32_t SetDispMask(int32_t mask);
int32_t DrawSync(int32_t mode);
int32_t LoadImage(Rect *rect, uint32_t *data);
void *ClearOTagR(uint32_t *ot, int32_t count);
void DrawPrim(void *primitive);
void PutDrawEnv(void *env);
void PutDispEnv(void *env);
void SetDefDrawEnv(void *env, int32_t x, int32_t y, int32_t w, int32_t h);
void SetDefDispEnv(void *env, int32_t x, int32_t y, int32_t w, int32_t h);
void SetGeomOffset(int32_t x, int32_t y);
void SetGeomScreen(int32_t height);
void ChangeClearRCnt(int32_t mode);

void InitCARD(int32_t val);
void StartCARD(void);
void StopCARD(void);
int32_t _bu_init(void);
int32_t SysEnqIntRP(int32_t priority, void *chain);
int32_t SysDeqIntRP(int32_t priority, void *chain);

int32_t PCinit(void);
int32_t PCclose(int32_t fd);
int32_t PClseek(int32_t fd, int32_t offset, int32_t mode);

void _SpuInit(void);
void SpuSetTransferCallback(void (*func)(void));
void SpuSetCommonAttr(void *attr);

int32_t PadGetState(int32_t port);
void PadSetActAlign(int32_t port, uint8_t *align);
void PadSetAct(int32_t port, uint8_t *act, int32_t length);
void PadInitMtap(void);

/* Unnamed in tools/sdk_names.txt. The stage-1 image calls them.
   The argument counts are the ones the drafts pass. */
void func_800765A8(void);
void func_800765EC(void);
void func_80076618(void);
void func_800770A4(void *block);
void func_8007F598(void);
void func_8007F660(void);
int32_t func_800818CC(void);
void func_80081964(void);
void _padSendAtLoadInfo(void);
void _padCmdParaMode(void);

int32_t resolve_read(const char *path, void *dest, uint32_t length);
int32_t track_list(uint32_t *count, uint32_t *positions);
int32_t play_track(int32_t track);
void stop_track(void);

#endif
