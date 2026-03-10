#pragma once
#include <stdint.h>

#ifdef ENGINE_EXPORTS
#  define ENGINE_API __declspec(dllexport)
#else
#  define ENGINE_API __declspec(dllimport)
#endif

typedef void*    EngineHandle;
typedef uint32_t ObjectID;
static const ObjectID INVALID_OBJECT = 0xFFFFFFFFu;

typedef void(*FnStatsUpdate)    (int stepCount, float simTime, float reynolds, float frameMs, void* user);
typedef void(*FnTransformChanged)(ObjectID id, const float* mat4, void* user);
typedef void(*FnObjectSelected) (ObjectID id, void* user);

#ifdef __cplusplus
extern "C" {
#endif

ENGINE_API EngineHandle Engine_Create        (void* hwnd, int width, int height);
ENGINE_API void         Engine_Destroy       (EngineHandle h);
ENGINE_API void         Engine_Resize        (EngineHandle h, int w, int ht);
ENGINE_API void         Engine_Tick          (EngineHandle h);

ENGINE_API void         Engine_SetWindSpeed  (EngineHandle h, float spd);
ENGINE_API void         Engine_SetViscosity  (EngineHandle h, float visc);
ENGINE_API void         Engine_Play          (EngineHandle h);
ENGINE_API void         Engine_Pause         (EngineHandle h);
ENGINE_API void         Engine_Reset         (EngineHandle h);
ENGINE_API int          Engine_GetStepCount  (EngineHandle h);
ENGINE_API float        Engine_GetReynolds   (EngineHandle h);
ENGINE_API float        Engine_GetSimTime    (EngineHandle h);
ENGINE_API float        Engine_GetFrameTimeMs(EngineHandle h);

ENGINE_API ObjectID     Engine_AddSphere (EngineHandle h, float cx, float cy, float cz, float r);
ENGINE_API ObjectID     Engine_AddBox    (EngineHandle h, float cx, float cy, float cz, float sx, float sy, float sz);
ENGINE_API ObjectID     Engine_LoadMesh  (EngineHandle h, const char* path);
ENGINE_API void         Engine_RemoveObject   (EngineHandle h, ObjectID id);
ENGINE_API void         Engine_SetObjectTransform(EngineHandle h, ObjectID id, const float* mat4);
ENGINE_API void         Engine_GetObjectTransform(EngineHandle h, ObjectID id, float* mat4);
ENGINE_API void         Engine_SetObjectSelected (EngineHandle h, ObjectID id, int selected);
ENGINE_API const char*  Engine_GetObjectName     (EngineHandle h, ObjectID id);

ENGINE_API void         Engine_SetSliceAxis    (EngineHandle h, int axis);
ENGINE_API void         Engine_SetSlicePosition(EngineHandle h, float pos);
ENGINE_API void         Engine_SetActiveField  (EngineHandle h, int field);
ENGINE_API void         Engine_SetParticleCount(EngineHandle h, int count);
ENGINE_API void         Engine_ShowParticles   (EngineHandle h, int show);
ENGINE_API void         Engine_ShowSlice       (EngineHandle h, int show);
ENGINE_API void         Engine_SetGizmoMode    (EngineHandle h, int mode);

ENGINE_API void         Engine_MouseDown  (EngineHandle h, int x, int y, int btn);
ENGINE_API void         Engine_MouseMove  (EngineHandle h, int x, int y);
ENGINE_API void         Engine_MouseUp    (EngineHandle h, int x, int y, int btn);
ENGINE_API void         Engine_MouseWheel (EngineHandle h, float delta);

ENGINE_API void         Engine_SetStatsCallback    (EngineHandle h, FnStatsUpdate fn, void* user);
ENGINE_API void         Engine_SetTransformCallback(EngineHandle h, FnTransformChanged fn, void* user);
ENGINE_API void         Engine_SetSelectionCallback(EngineHandle h, FnObjectSelected fn, void* user);

#ifdef __cplusplus
}
#endif
