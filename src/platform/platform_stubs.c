/* Compile-check stubs for src/platform/platform_api.h.

   These bodies return zero and write nothing. They are not replay
   stand-ins. tools/stage1_replay.py must not link this file. */

#include "platform_api.h"

#include <stdarg.h>

int32_t VSync(int32_t mode) { (void)mode; return 0; }
int32_t MemCardSync(int32_t mode, int32_t *cmds, int32_t *result) {
    (void)mode; (void)cmds; (void)result; return 0;
}
void MemCardCallback(void (*func)(void)) { (void)func; }
int32_t MemCardExist(int32_t channel) { (void)channel; return 0; }
int32_t MemCardAccept(int32_t channel) { (void)channel; return 0; }

void *memset(void *dst, int fill, size_t length) {
    (void)fill; (void)length; return dst;
}
int toupper(int ch) { return ch; }
int tolower(int ch) { return ch; }
char *strcat(char *dst, const char *src) { (void)src; return dst; }
char *strcpy(char *dst, const char *src) { (void)src; return dst; }
size_t strlen(const char *src) { (void)src; return 0; }
int sprintf(char *dst, const char *fmt, ...) { (void)dst; (void)fmt; return 0; }

void EnterCriticalSection(void) {}
void ExitCriticalSection(void) {}
int32_t SetRCnt(uint32_t spec, uint16_t target, int32_t mode) {
    (void)spec; (void)target; (void)mode; return 0;
}
int32_t GetRCnt(uint32_t spec) { (void)spec; return 0; }
int32_t StartRCnt(uint32_t spec) { (void)spec; return 0; }
int32_t StopRCnt(uint32_t spec) { (void)spec; return 0; }
int32_t ResetRCnt(uint32_t spec) { (void)spec; return 0; }

int32_t CdInit(void) { return 0; }
int32_t CdGetToc(CdlLOC *toc) { (void)toc; return 0; }
int32_t CdControl(uint8_t com, uint8_t *param, uint8_t *result) {
    (void)com; (void)param; (void)result; return 0;
}
int32_t CdControlB(uint8_t com, uint8_t *param, uint8_t *result) {
    (void)com; (void)param; (void)result; return 0;
}
int32_t CdGetSector(void *dest, int32_t words) { (void)dest; (void)words; return 0; }
void (*CdSyncCallback(void (*func)(uint8_t, uint8_t)))(uint8_t, uint8_t) {
    (void)func; return 0;
}
void (*CdReadyCallback(void (*func)(int32_t, uint8_t *)))(int32_t, uint8_t *) {
    (void)func; return 0;
}
void (*CdDataCallback(void (*func)(void)))(void) { (void)func; return 0; }
int32_t CdPosToInt(const CdlLOC *loc) { (void)loc; return 0; }
void CdIntToPos(int32_t sector, CdlLOC *loc) { (void)sector; (void)loc; }
int32_t CdRead(int32_t sectors, uint32_t *dest, int32_t mode) {
    (void)sectors; (void)dest; (void)mode; return 0;
}
int32_t CdReadSync(int32_t mode, uint8_t *result) { (void)mode; (void)result; return 0; }
int32_t CdDiskReady(int32_t mode) { (void)mode; return 0; }

int32_t ResetGraph(int32_t mode) { (void)mode; return 0; }
int32_t SetDispMask(int32_t mask) { (void)mask; return 0; }
int32_t DrawSync(int32_t mode) { (void)mode; return 0; }
int32_t LoadImage(Rect *rect, uint32_t *data) { (void)rect; (void)data; return 0; }
void *ClearOTagR(uint32_t *ot, int32_t count) { (void)count; return ot; }
void DrawPrim(void *primitive) { (void)primitive; }
void PutDrawEnv(void *env) { (void)env; }
void PutDispEnv(void *env) { (void)env; }
void SetDefDrawEnv(void *env, int32_t x, int32_t y, int32_t w, int32_t h) {
    (void)env; (void)x; (void)y; (void)w; (void)h;
}
void SetDefDispEnv(void *env, int32_t x, int32_t y, int32_t w, int32_t h) {
    (void)env; (void)x; (void)y; (void)w; (void)h;
}
void SetGeomOffset(int32_t x, int32_t y) { (void)x; (void)y; }
void SetGeomScreen(int32_t height) { (void)height; }
void ChangeClearRCnt(int32_t mode) { (void)mode; }

void InitCARD(int32_t val) { (void)val; }
void StartCARD(void) {}
void StopCARD(void) {}
int32_t _bu_init(void) { return 0; }
int32_t SysEnqIntRP(int32_t priority, void *chain) { (void)priority; (void)chain; return 0; }
int32_t SysDeqIntRP(int32_t priority, void *chain) { (void)priority; (void)chain; return 0; }

int32_t PCinit(void) { return 0; }
int32_t PCclose(int32_t fd) { (void)fd; return 0; }
int32_t PClseek(int32_t fd, int32_t offset, int32_t mode) {
    (void)fd; (void)offset; (void)mode; return 0;
}

void _SpuInit(void) {}
void SpuSetTransferCallback(void (*func)(void)) { (void)func; }
void SpuSetCommonAttr(void *attr) { (void)attr; }

int32_t PadGetState(int32_t port) { (void)port; return 0; }
void PadSetActAlign(int32_t port, uint8_t *align) { (void)port; (void)align; }
void PadSetAct(int32_t port, uint8_t *act, int32_t length) {
    (void)port; (void)act; (void)length;
}
void PadInitMtap(void) {}

void func_800765A8(void) {}
void func_800765EC(void) {}
void func_80076618(void) {}
void func_800770A4(void *block) { (void)block; }
void func_8007F598(void) {}
void func_8007F660(void) {}
int32_t func_800818CC(void) { return 0; }
void func_80081964(void) {}
void _padSendAtLoadInfo(void) {}
void _padCmdParaMode(void) {}

int32_t resolve_read(const char *path, void *dest, uint32_t length) {
    (void)path; (void)dest; (void)length; return 0;
}
int32_t track_list(uint32_t *count, uint32_t *positions) {
    (void)count; (void)positions; return 0;
}
int32_t play_track(int32_t track) { (void)track; return 0; }
void stop_track(void) {}
