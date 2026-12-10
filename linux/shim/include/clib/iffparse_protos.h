/* Shim <clib/iffparse_protos.h>: iffparse.library functions (NDK
 * signatures; struct Hook is left opaque). */
#ifndef CLIB_IFFPARSE_PROTOS_H
#define CLIB_IFFPARSE_PROTOS_H
#include <libraries/iffparse.h>

struct IFFHandle *AllocIFF(void);
LONG  OpenIFF(struct IFFHandle *iff, LONG rwMode);
LONG  ParseIFF(struct IFFHandle *iff, LONG control);
void  CloseIFF(struct IFFHandle *iff);
void  FreeIFF(struct IFFHandle *iff);

LONG  ReadChunkBytes(struct IFFHandle *iff, APTR buf, LONG numBytes);
LONG  WriteChunkBytes(struct IFFHandle *iff, APTR buf, LONG numBytes);
LONG  ReadChunkRecords(struct IFFHandle *iff, APTR buf,
                       LONG bytesPerRecord, LONG numRecords);
LONG  WriteChunkRecords(struct IFFHandle *iff, APTR buf,
                        LONG bytesPerRecord, LONG numRecords);

LONG  PushChunk(struct IFFHandle *iff, LONG type, LONG id, LONG size);
LONG  PopChunk(struct IFFHandle *iff);

LONG  EntryHandler(struct IFFHandle *iff, LONG type, LONG id,
                   LONG position, struct Hook *handler, APTR object);
LONG  ExitHandler(struct IFFHandle *iff, LONG type, LONG id,
                  LONG position, struct Hook *handler, APTR object);
LONG  PropChunk(struct IFFHandle *iff, LONG type, LONG id);
LONG  PropChunks(struct IFFHandle *iff, LONG *propArray, LONG numPairs);
LONG  StopChunk(struct IFFHandle *iff, LONG type, LONG id);
LONG  StopChunks(struct IFFHandle *iff, LONG *propArray, LONG numPairs);
LONG  CollectionChunk(struct IFFHandle *iff, LONG type, LONG id);
LONG  CollectionChunks(struct IFFHandle *iff, LONG *propArray,
                       LONG numPairs);
LONG  StopOnExit(struct IFFHandle *iff, LONG type, LONG id);

struct StoredProperty  *FindProp(struct IFFHandle *iff, LONG type, LONG id);
struct CollectionItem  *FindCollection(struct IFFHandle *iff,
                                       LONG type, LONG id);
struct ContextNode     *FindPropContext(struct IFFHandle *iff);
struct ContextNode     *CurrentChunk(struct IFFHandle *iff);
struct ContextNode     *ParentChunk(struct ContextNode *contextNode);

struct LocalContextItem *AllocLocalItem(LONG type, LONG id, LONG ident,
                                        LONG dataSize);
APTR  LocalItemData(struct LocalContextItem *localItem);
void  SetLocalItemPurge(struct LocalContextItem *localItem,
                        struct Hook *purgeHook);
void  FreeLocalItem(struct LocalContextItem *localItem);
struct LocalContextItem *FindLocalItem(struct IFFHandle *iff, LONG type,
                                       LONG id, LONG ident);
LONG  StoreLocalItem(struct IFFHandle *iff, struct LocalContextItem *localItem,
                     LONG position);
void  StoreItemInContext(struct IFFHandle *iff,
                         struct LocalContextItem *localItem,
                         struct ContextNode *contextNode);

void  InitIFF(struct IFFHandle *iff, LONG flags, struct Hook *streamHook);
void  InitIFFasDOS(struct IFFHandle *iff);
void  InitIFFasClip(struct IFFHandle *iff);
struct ClipboardHandle *OpenClipboard(LONG unitNumber);
void  CloseClipboard(struct ClipboardHandle *clipHandle);

LONG  GoodID(LONG id);
LONG  GoodType(LONG type);
STRPTR IDtoStr(LONG id, STRPTR buf);
#endif
