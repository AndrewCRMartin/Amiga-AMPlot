/* Prototypes for functions defined in main.c */
int main(int argc,
         char **argv);
int IDCMPLoop(void);
int Cleanup(void);
int OpenLibraries(void);
int OpenDisplay(void);
int HandleMenu(USHORT firstcode);
int RefreshScreen(void);
int HandleGadget(struct Gadget *gadget);
int HandleEvent(APTR object);
int SetDefaults(int NoTooltypes);
int OffPieMenus(void);
int OnPieMenus(void);
int ClearWindow(struct Window *wind);
int ProcessToolTypes(void);
int GetScreenSizes(int *ScrHeight,
                   int *ScrWidth);
int UpdateChecks(void);
#ifdef __linux__
int SyncComplementColours(void);                /* 10.12.26                */
ULONG ScreenRGB(int colour);
int SetPenScreenColour(int pen);
#endif
