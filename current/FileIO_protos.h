/* Prototypes for functions defined in FileIO.c */
int ReadData(struct FileHandle *fh);
int AllocBarLabels(void);
int UncacheBarLabels(void);
int UncacheKeytext(void);
int SetFillDatasets(void);
int ClearPlots(int force);
DATASET *AllocDataset(int ndata,
                      DATASET *reset);
int SaveGraph(struct FileHandle *fh);
