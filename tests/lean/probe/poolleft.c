/* poolleft: what a program that leaves objects behind costs, round by round: 200 objects made, all but LEFT of them
 * (spread over them) disposed. Prints the free memory lost since the start after each round. ARGS: LEFT KEEPOPEN */
#include <stdio.h>
#include <stdlib.h>
#include <exec/memory.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
struct Library *MUIMasterBase; ULONG __stack = 65536; static Object *o[200];
int main(int argc, char **argv)
{
    int left = argc > 1 ? atoi(argv[1]) : 1, round, i; ULONG start = 0; struct Library *hold;
    if (!(MUIMasterBase = hold = OpenLibrary("muimaster.library", 19))) return 20;
    for (round = 0; round < 21; round++)
    {
        for (i = 0; i < 200; i++) o[i] = TextObject, MUIA_Text_Contents, "some text", MUIA_ObjectID, i, End;
        for (i = 0; i < 200; i++) if (!left || i % (200 / left) != 7 || !round) MUI_DisposeObject(o[i]);
        if (!round) start = AvailMem(MEMF_ANY); else if (round % 4 == 0) { printf("round %d: %ld\n", round, start - AvailMem(MEMF_ANY)); fflush(stdout); }
    }
    CloseLibrary(hold); return 0;
}
