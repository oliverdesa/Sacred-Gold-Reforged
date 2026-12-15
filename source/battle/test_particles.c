// Host regression for the shared particle reader. No game files required.
#include <assert.h>
#include <stdint.h>
#include <string.h>

void *HeartGold_ParticleRead(uint32_t, uint32_t, uint32_t);
static uint32_t attempts[2], available;
static unsigned count, reads;
static char buffer[64];

uint32_t ParticleTest_Length(uint32_t archive, uint32_t file)
{
    assert(archive == 6 && file == 331);
    return sizeof buffer;
}

void *ParticleTest_Allocate(uint32_t heap, uint32_t size, int clear,
                            const char *label, uint32_t line)
{
    assert(count < 2 && size == sizeof buffer && !clear);
    assert(!strcmp(label, "arc_tool.c") && line == 187);
    attempts[count++] = heap;
    return available == heap ? buffer : NULL;
}

void ParticleTest_Read(void *dest, uint32_t archive, uint32_t file)
{
    assert(dest == buffer && archive == 6 && file == 331);
    ++reads;
}

static void check(uint32_t request, uint32_t success, unsigned expected)
{
    count = reads = 0;
    available = success;
    void *result = HeartGold_ParticleRead(6, 331, request);
    assert(result == (success ? buffer : NULL));
    assert(reads == !!success && count == expected);
    assert(attempts[0] == (request & 0xffff));
    if (count == 2)
        assert(attempts[1] == 0x8012);
}

int main(void)
{
    check(0xffff8013, 0x8013, 1);
    check(0x8013, 0x8012, 2);
    check(0x8013, 0, 2);
    check(19, 0, 1);
    check(18, 18, 1);
    check(0x8012, 0, 1);
    return 0;
}
