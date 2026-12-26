/* SDL3 OS/2 phase-0 smoke test: platform layer (thread, mutex, sem, cond, timer, fs, loadso). */
#include <SDL3/SDL.h>
#include <stdio.h>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s  (%s)\n", __LINE__, #c, SDL_GetError()); fails++; } else printf("ok   %s\n", #c); } while (0)

static SDL_Mutex *mtx; static SDL_Semaphore *sem; static SDL_Condition *cond;
static int counter, ready;

static int SDLCALL worker(void *arg)
{
    int i;
    for (i = 0; i < 1000; i++) { SDL_LockMutex(mtx); counter++; SDL_UnlockMutex(mtx); }
    SDL_SignalSemaphore(sem);
    SDL_LockMutex(mtx); ready = 1; SDL_SignalCondition(cond); SDL_UnlockMutex(mtx);
    return (int)(size_t)arg;
}

int main(void)
{
    int v = SDL_GetVersion(), status = -1;
    SDL_Thread *t1, *t2;
    Uint64 t0, dt;
    char *p;
    SDL_SharedObject *so;

    printf("SDL %d.%d.%d platform=%s\n", SDL_VERSIONNUM_MAJOR(v), SDL_VERSIONNUM_MINOR(v), SDL_VERSIONNUM_MICRO(v), SDL_GetPlatform());
    CHECK(SDL_Init(0));

    mtx = SDL_CreateMutex(); sem = SDL_CreateSemaphore(0); cond = SDL_CreateCondition();
    CHECK(mtx && sem && cond);
    CHECK(SDL_TryLockMutex(mtx)); SDL_LockMutex(mtx); SDL_UnlockMutex(mtx); SDL_UnlockMutex(mtx); /* recursive */

    t1 = SDL_CreateThread(worker, "w1", (void *)7); t2 = SDL_CreateThread(worker, "w2", (void *)9);
    CHECK(t1 && t2);
    CHECK(SDL_WaitSemaphoreTimeout(sem, 5000));
    CHECK(SDL_WaitSemaphoreTimeout(sem, 5000));
    SDL_LockMutex(mtx); while (!ready) SDL_WaitConditionTimeout(cond, mtx, 2000); SDL_UnlockMutex(mtx);
    SDL_WaitThread(t1, &status); CHECK(status == 7);
    SDL_WaitThread(t2, &status); CHECK(status == 9);
    CHECK(counter == 2000);
    CHECK(SDL_GetSemaphoreValue(sem) == 0);
    t0 = SDL_GetTicks(); CHECK(!SDL_WaitSemaphoreTimeout(sem, 100)); dt = SDL_GetTicks() - t0;
    printf("     sem timeout took %u ms\n", (unsigned)dt); CHECK(dt >= 90 && dt < 400);

    t0 = SDL_GetTicksNS(); SDL_Delay(50); dt = (SDL_GetTicksNS() - t0) / 1000000;
    printf("     SDL_Delay(50) took %u ms, perf freq %u\n", (unsigned)dt, (unsigned)SDL_GetPerformanceFrequency());
    CHECK(dt >= 45 && dt < 200);

    p = SDL_GetBasePath(); printf("     base path: %s\n", p ? p : "(null)"); CHECK(p != NULL);
    p = SDL_GetPrefPath("SDL3OS2", "t0"); printf("     pref path: %s\n", p ? p : "(null)"); CHECK(p != NULL);
    SDL_free(p);
    p = SDL_GetCurrentDirectory(); printf("     cwd: %s\n", p ? p : "(null)"); CHECK(p != NULL); SDL_free(p);

    so = SDL_LoadObject("sdl3.dll"); CHECK(so != NULL);
    if (so) { CHECK(SDL_LoadFunction(so, "SDL_Init") != NULL); SDL_UnloadObject(so); }

    { SDL_DateTime dt2; SDL_Time now; CHECK(SDL_GetCurrentTime(&now)); CHECK(SDL_TimeToDateTime(now, &dt2, true)); printf("     now: %04d-%02d-%02d %02d:%02d\n", dt2.year, dt2.month, dt2.day, dt2.hour, dt2.minute); }
    { SDL_PathInfo info; CHECK(SDL_GetPathInfo(".", &info) && info.type == SDL_PATHTYPE_DIRECTORY); }
    { int n = 0; char **l = SDL_GlobDirectory(".", "*", 0, &n); printf("     dir entries: %d\n", n); CHECK(l != NULL); SDL_free(l); }
    { SDL_IOStream *io = SDL_IOFromFile("t0.tmp", "wb"); CHECK(io != NULL); if (io) { SDL_WriteIO(io, "hello", 5); SDL_CloseIO(io); } size_t sz; void *d = SDL_LoadFile("t0.tmp", &sz); CHECK(d && sz == 5); SDL_free(d); SDL_RemovePath("t0.tmp"); }

    SDL_DestroyCondition(cond); SDL_DestroySemaphore(sem); SDL_DestroyMutex(mtx);
    SDL_Quit();
    printf(fails ? "RESULT: %d FAILURES\n" : "RESULT: ALL OK\n", fails);
    return fails != 0;
}
