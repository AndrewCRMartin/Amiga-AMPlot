/* Shim <clib/asl_protos.h>: asl.library (file requester only). */
#ifndef CLIB_ASL_PROTOS_H
#define CLIB_ASL_PROTOS_H
#include <libraries/asl.h>

/* V36 */
struct FileRequester *AllocFileRequest(void);
void  FreeFileRequest(struct FileRequester *fileReq);
BOOL  RequestFile(struct FileRequester *fileReq);
APTR  AllocAslRequest(ULONG reqType, struct TagItem *tagList);
void  FreeAslRequest(APTR requester);
BOOL  AslRequest(APTR requester, struct TagItem *tagList);
/* varargs: tags are read as ULONG, data as pointer-sized for the tags
 * whose data is a pointer (ASL_Hail, ASL_Window, ASL_File, ...) */
APTR  AllocAslRequestTags(ULONG reqType, ULONG tag1, ...);
BOOL  AslRequestTags(APTR requester, ULONG tag1, ...);
#endif
