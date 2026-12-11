/* Prototypes for functions defined in rexx.c */
void RexxSave(struct RexxMsg *rexxmsg);
void RexxParse(struct RexxMsg *rexxmsg);
void RexxParseNoR(struct RexxMsg *rexxmsg);
void RexxDraw(struct RexxMsg *rexxmsg);
void RexxPen(struct RexxMsg *rexxmsg);
void RexxLStyle(struct RexxMsg *rexxmsg);
void RexxQuit(struct RexxMsg *rexxmsg);
void RexxDataset(struct RexxMsg *rexxmsg);
void RexxEmpty(struct RexxMsg *rexxmsg);
void RexxGet(struct RexxMsg *rexxmsg);
void RexxFunc(double x,
              double *p,
              int np);
void RexxSetVal(struct RexxMsg *rexxmsg);
void RexxCBounds(struct RexxMsg *rexxmsg);
int RexxDebug(void);
void RexxEnd(struct RexxMsg *rexxmsg);
void RexxEndPlot(struct RexxMsg *rexxmsg);
void RexxNoFZero(struct RexxMsg *rexxmsg);
void RexxNoEPSF(struct RexxMsg *rexxmsg);
void RexxNoShr(struct RexxMsg *rexxmsg);
void RexxFillAll(struct RexxMsg *rexxmsg);
void RexxXLab(struct RexxMsg *rexxmsg);
void RexxYLab(struct RexxMsg *rexxmsg);
void RexxNoRegW(struct RexxMsg *rexxmsg);
void RexxNoReg(struct RexxMsg *rexxmsg);
void RexxNoRxW(struct RexxMsg *rexxmsg);
void RexxNoRx(struct RexxMsg *rexxmsg);
void RexxNoRob(struct RexxMsg *rexxmsg);
void RexxNoFour(struct RexxMsg *rexxmsg);
void RexxNoBox(struct RexxMsg *rexxmsg);
void RexxNoGrid(struct RexxMsg *rexxmsg);
void RexxUneject(struct RexxMsg *rexxmsg);
void RexxStacked(struct RexxMsg *rexxmsg);
void RexxCalcBounds(struct RexxMsg *rexxmsg);
void RexxCalcTicks(struct RexxMsg *rexxmsg);
void RexxMark(struct RexxMsg *rexxmsg);
void RexxOpen(struct RexxMsg *rexxmsg);
void RexxNoCXLab(struct RexxMsg *rexxmsg);
void RexxBPLOff(struct RexxMsg *rexxmsg);
void RexxBPLOn(struct RexxMsg *rexxmsg);
void RexxBPLab(struct RexxMsg *rexxmsg);
void RexxKeyText(struct RexxMsg *rexxmsg);
void RexxFill(struct RexxMsg *rexxmsg);
void RexxKeyFont(struct RexxMsg *rexxmsg);
void RexxPSPlot(struct RexxMsg *rexxmsg);
void RexxHPGLPlot(struct RexxMsg *rexxmsg);
void RexxDR2DPlot(struct RexxMsg *rexxmsg);
void RexxSVGPlot(struct RexxMsg *rexxmsg);
void RexxPDFPlot(struct RexxMsg *rexxmsg);
void RexxPNGPlot(struct RexxMsg *rexxmsg);
void RexxInstall(struct RexxMsg *rexxmsg);
void RexxStyle(struct RexxMsg *rexxmsg);
void RexxAutoOn(struct RexxMsg *rexxmsg);
void RexxAutoOff(struct RexxMsg *rexxmsg);
void RexxReplot(struct RexxMsg *rexxmsg);
int InitRexx(void);
int WaitForRexx(void);
/* 11.12.26 */
void ClearMacroDrawing(void);
void DrawMacroDrawing(int destination, struct FileHandle *fh);
int MacroDrawingKept(void);
void RexxClearDraw(struct RexxMsg *rexxmsg);
#ifdef __linux__
void NoteInstalledMacro(void);
#endif
