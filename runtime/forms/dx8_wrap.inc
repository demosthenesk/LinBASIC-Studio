/* dx8_wrap.inc - made by dx8wrap.py: the members of DirectX 8 for VB that are those of DirectX 7 - do not edit */

static_assert(sizeof(DX8_D3DVECTOR) == sizeof(DX_D3DVECTOR), "D3DVECTOR");
static_assert(sizeof(DX8_DIDEVCAPS) == sizeof(DX_DIDEVCAPS), "DIDEVCAPS");
static_assert(sizeof(DX8_DIJOYSTATE) == sizeof(DX_DIJOYSTATE), "DIJOYSTATE");
static_assert(sizeof(DX8_DIJOYSTATE2) == sizeof(DX_DIJOYSTATE2), "DIJOYSTATE2");
static_assert(sizeof(DX8_DIKEYBOARDSTATE) == sizeof(DX_DIKEYBOARDSTATE), "DIKEYBOARDSTATE");
static_assert(sizeof(DX8_DIMOUSESTATE) == sizeof(DX_DIMOUSESTATE), "DIMOUSESTATE");
static_assert(sizeof(DX8_DMUS_NOTE_PMSG) == sizeof(DX_DMUS_NOTE_PMSG), "DMUS_NOTE_PMSG");
static_assert(sizeof(DX8_DMUS_TIMESIGNATURE) == sizeof(DX_DMUS_TIMESIGNATURE), "DMUS_TIMESIGNATURE");
static_assert(sizeof(DX8_DS3DBUFFER) == sizeof(DX_DS3DBUFFER), "DS3DBUFFER");
static_assert(sizeof(DX8_DS3DLISTENER) == sizeof(DX_DS3DLISTENER), "DS3DLISTENER");
static_assert(sizeof(DX8_DSBCAPS) == sizeof(DX_DSBCAPS), "DSBCAPS");
static_assert(sizeof(DX8_DSCAPS) == sizeof(DX_DSCAPS), "DSCAPS");
static_assert(sizeof(DX8_DSCBCAPS) == sizeof(DX_DSCBCAPS), "DSCBCAPS");
static_assert(sizeof(DX8_DSCCAPS) == sizeof(DX_DSCCAPS), "DSCCAPS");
static_assert(sizeof(DX8_DSCURSORS) == sizeof(DX_DSCURSORS), "DSCURSORS");
static_assert(sizeof(DX8_WAVEFORMATEX) == sizeof(DX_WAVEFORMATEX), "WAVEFORMATEX");

DXM8(DirectSound8, GetCaps)(dxif *self, DX8_DSCAPS *Caps)
{
    DXHR hr = dxm_DirectSound_GetCaps(self, (DX_DSCAPS *)Caps);
    return hr;
}
DXM8(DirectSound8, DuplicateSoundBuffer)(dxif *self, dxif *original, dxif **Duplicate)
{
    DXHR hr = dxm_DirectSound_DuplicateSoundBuffer(self, original, Duplicate);
    if (hr >= 0) d8_rewrap(Duplicate, "DirectSoundSecondaryBuffer8");
    return hr;
}
DXM8(DirectSound8, GetSpeakerConfig)(dxif *self, vb_i32 *speakerConfig)
{
    DXHR hr = dxm_DirectSound_GetSpeakerConfig(self, speakerConfig);
    return hr;
}
DXM8(DirectSound8, SetSpeakerConfig)(dxif *self, vb_i32 speakerConfig)
{
    DXHR hr = dxm_DirectSound_SetSpeakerConfig(self, speakerConfig);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetDirectSound3DBuffer)(dxif *self, dxif **lpdsb)
{
    DXHR hr = dxm_DirectSoundBuffer_GetDirectSound3DBuffer(self, lpdsb);
    if (hr >= 0) d8_rewrap(lpdsb, "DirectSound3DBuffer8");
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetCaps)(dxif *self, DX8_DSBCAPS *Caps)
{
    DXHR hr = dxm_DirectSoundBuffer_GetCaps(self, (DX_DSBCAPS *)Caps);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetCurrentPosition)(dxif *self, DX8_DSCURSORS *cursors)
{
    DXHR hr = dxm_DirectSoundBuffer_GetCurrentPosition(self, (DX_DSCURSORS *)cursors);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetFormat)(dxif *self, DX8_WAVEFORMATEX *Format)
{
    DXHR hr = dxm_DirectSoundBuffer_GetFormat(self, (DX_WAVEFORMATEX *)Format);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetVolume)(dxif *self, vb_i32 *volume)
{
    DXHR hr = dxm_DirectSoundBuffer_GetVolume(self, volume);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetPan)(dxif *self, vb_i32 *pan)
{
    DXHR hr = dxm_DirectSoundBuffer_GetPan(self, pan);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetFrequency)(dxif *self, vb_i32 *frequency)
{
    DXHR hr = dxm_DirectSoundBuffer_GetFrequency(self, frequency);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, GetStatus)(dxif *self, vb_i32 *status)
{
    DXHR hr = dxm_DirectSoundBuffer_GetStatus(self, status);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, WriteBuffer)(dxif *self, vb_i32 Start, vb_i32 Size, void *Buffer, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundBuffer_WriteBuffer(self, Start, Size, Buffer, flags);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, ReadBuffer)(dxif *self, vb_i32 Start, vb_i32 Size, void *Buffer, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundBuffer_ReadBuffer(self, Start, Size, Buffer, flags);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, Play)(dxif *self, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundBuffer_Play(self, flags);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, SetCurrentPosition)(dxif *self, vb_i32 newPosition)
{
    DXHR hr = dxm_DirectSoundBuffer_SetCurrentPosition(self, newPosition);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, SetVolume)(dxif *self, vb_i32 volume)
{
    DXHR hr = dxm_DirectSoundBuffer_SetVolume(self, volume);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, SetPan)(dxif *self, vb_i32 pan)
{
    DXHR hr = dxm_DirectSoundBuffer_SetPan(self, pan);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, SetFrequency)(dxif *self, vb_i32 frequency)
{
    DXHR hr = dxm_DirectSoundBuffer_SetFrequency(self, frequency);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, Stop)(dxif *self)
{
    DXHR hr = dxm_DirectSoundBuffer_Stop(self);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, SetNotificationPositions)(dxif *self, vb_i32 nElements, vbvar *psa)
{
    DXHR hr = dxm_DirectSoundBuffer_SetNotificationPositions(self, nElements, psa);
    return hr;
}
DXM8(DirectSoundSecondaryBuffer8, SaveToFile)(dxif *self, vb_wchar *filename)
{
    DXHR hr = dxm_DirectSoundBuffer_SaveToFile(self, filename);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetDirectSoundBuffer)(dxif *self, dxif **retVal)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetDirectSoundBuffer(self, retVal);
    if (hr >= 0) d8_rewrap(retVal, "DirectSoundSecondaryBuffer8");
    return hr;
}
DXM8(DirectSound3DBuffer8, GetAllParameters)(dxif *self, DX8_DS3DBUFFER *Buffer)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetAllParameters(self, (DX_DS3DBUFFER *)Buffer);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetConeAngles)(dxif *self, vb_i32 *inCone, vb_i32 *outCone)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetConeAngles(self, inCone, outCone);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetConeOrientation)(dxif *self, DX8_D3DVECTOR *orientation)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetConeOrientation(self, (DX_D3DVECTOR *)orientation);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetConeOutsideVolume)(dxif *self, vb_i32 *coneOutsideVolume)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetConeOutsideVolume(self, coneOutsideVolume);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetMaxDistance)(dxif *self, float *maxDistance)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetMaxDistance(self, maxDistance);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetMinDistance)(dxif *self, float *minDistance)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetMinDistance(self, minDistance);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetMode)(dxif *self, vb_i32 *Mode)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetMode(self, Mode);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetPosition)(dxif *self, DX8_D3DVECTOR *Position)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetPosition(self, (DX_D3DVECTOR *)Position);
    return hr;
}
DXM8(DirectSound3DBuffer8, GetVelocity)(dxif *self, DX8_D3DVECTOR *velocity)
{
    DXHR hr = dxm_DirectSound3DBuffer_GetVelocity(self, (DX_D3DVECTOR *)velocity);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetAllParameters)(dxif *self, DX8_DS3DBUFFER *Buffer, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetAllParameters(self, (DX_DS3DBUFFER *)Buffer, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetConeAngles)(dxif *self, vb_i32 inCone, vb_i32 outCone, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetConeAngles(self, inCone, outCone, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetConeOrientation)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetConeOrientation(self, x, y, z, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetConeOutsideVolume)(dxif *self, vb_i32 coneOutsideVolume, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetConeOutsideVolume(self, coneOutsideVolume, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetMaxDistance)(dxif *self, float maxDistance, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetMaxDistance(self, maxDistance, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetMinDistance)(dxif *self, float minDistance, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetMinDistance(self, minDistance, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetMode)(dxif *self, vb_i32 Mode, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetMode(self, Mode, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetPosition)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetPosition(self, x, y, z, applyFlag);
    return hr;
}
DXM8(DirectSound3DBuffer8, SetVelocity)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DBuffer_SetVelocity(self, x, y, z, applyFlag);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, GetDirectSound3DListener)(dxif *self, dxif **lpdsl)
{
    DXHR hr = dxm_DirectSoundBuffer_GetDirectSound3DListener(self, lpdsl);
    if (hr >= 0) d8_rewrap(lpdsl, "DirectSound3DListener8");
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, GetCaps)(dxif *self, DX8_DSBCAPS *Caps)
{
    DXHR hr = dxm_DirectSoundBuffer_GetCaps(self, (DX_DSBCAPS *)Caps);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, GetCurrentPosition)(dxif *self, DX8_DSCURSORS *cursors)
{
    DXHR hr = dxm_DirectSoundBuffer_GetCurrentPosition(self, (DX_DSCURSORS *)cursors);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, GetFormat)(dxif *self, DX8_WAVEFORMATEX *Format)
{
    DXHR hr = dxm_DirectSoundBuffer_GetFormat(self, (DX_WAVEFORMATEX *)Format);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, GetVolume)(dxif *self, vb_i32 *volume)
{
    DXHR hr = dxm_DirectSoundBuffer_GetVolume(self, volume);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, GetPan)(dxif *self, vb_i32 *pan)
{
    DXHR hr = dxm_DirectSoundBuffer_GetPan(self, pan);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, GetStatus)(dxif *self, vb_i32 *status)
{
    DXHR hr = dxm_DirectSoundBuffer_GetStatus(self, status);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, WriteBuffer)(dxif *self, vb_i32 Start, vb_i32 Size, void *Buffer, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundBuffer_WriteBuffer(self, Start, Size, Buffer, flags);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, ReadBuffer)(dxif *self, vb_i32 Start, vb_i32 Size, void *Buffer, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundBuffer_ReadBuffer(self, Start, Size, Buffer, flags);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, Play)(dxif *self, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundBuffer_Play(self, flags);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, SetFormat)(dxif *self, DX8_WAVEFORMATEX *Format)
{
    DXHR hr = dxm_DirectSoundBuffer_SetFormat(self, (DX_WAVEFORMATEX *)Format);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, SetVolume)(dxif *self, vb_i32 volume)
{
    DXHR hr = dxm_DirectSoundBuffer_SetVolume(self, volume);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, SetPan)(dxif *self, vb_i32 pan)
{
    DXHR hr = dxm_DirectSoundBuffer_SetPan(self, pan);
    return hr;
}
DXM8(DirectSoundPrimaryBuffer8, Stop)(dxif *self)
{
    DXHR hr = dxm_DirectSoundBuffer_Stop(self);
    return hr;
}
DXM8(DirectSound3DListener8, GetAllParameters)(dxif *self, DX8_DS3DLISTENER *listener)
{
    DXHR hr = dxm_DirectSound3DListener_GetAllParameters(self, (DX_DS3DLISTENER *)listener);
    return hr;
}
DXM8(DirectSound3DListener8, GetDistanceFactor)(dxif *self, float *distanceFactor)
{
    DXHR hr = dxm_DirectSound3DListener_GetDistanceFactor(self, distanceFactor);
    return hr;
}
DXM8(DirectSound3DListener8, GetDopplerFactor)(dxif *self, float *dopplerFactor)
{
    DXHR hr = dxm_DirectSound3DListener_GetDopplerFactor(self, dopplerFactor);
    return hr;
}
DXM8(DirectSound3DListener8, GetOrientation)(dxif *self, DX8_D3DVECTOR *orientFront, DX8_D3DVECTOR *orientTop)
{
    DXHR hr = dxm_DirectSound3DListener_GetOrientation(self, (DX_D3DVECTOR *)orientFront, (DX_D3DVECTOR *)orientTop);
    return hr;
}
DXM8(DirectSound3DListener8, GetPosition)(dxif *self, DX8_D3DVECTOR *Position)
{
    DXHR hr = dxm_DirectSound3DListener_GetPosition(self, (DX_D3DVECTOR *)Position);
    return hr;
}
DXM8(DirectSound3DListener8, GetRolloffFactor)(dxif *self, float *rolloffFactor)
{
    DXHR hr = dxm_DirectSound3DListener_GetRolloffFactor(self, rolloffFactor);
    return hr;
}
DXM8(DirectSound3DListener8, GetVelocity)(dxif *self, DX8_D3DVECTOR *velocity)
{
    DXHR hr = dxm_DirectSound3DListener_GetVelocity(self, (DX_D3DVECTOR *)velocity);
    return hr;
}
DXM8(DirectSound3DListener8, SetAllParameters)(dxif *self, DX8_DS3DLISTENER *listener, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DListener_SetAllParameters(self, (DX_DS3DLISTENER *)listener, applyFlag);
    return hr;
}
DXM8(DirectSound3DListener8, SetDistanceFactor)(dxif *self, float distanceFactor, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DListener_SetDistanceFactor(self, distanceFactor, applyFlag);
    return hr;
}
DXM8(DirectSound3DListener8, SetDopplerFactor)(dxif *self, float dopplerFactor, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DListener_SetDopplerFactor(self, dopplerFactor, applyFlag);
    return hr;
}
DXM8(DirectSound3DListener8, SetOrientation)(dxif *self, float xFront, float yFront, float zFront, float xTop, float yTop, float zTop, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DListener_SetOrientation(self, xFront, yFront, zFront, xTop, yTop, zTop, applyFlag);
    return hr;
}
DXM8(DirectSound3DListener8, SetPosition)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DListener_SetPosition(self, x, y, z, applyFlag);
    return hr;
}
DXM8(DirectSound3DListener8, SetRolloffFactor)(dxif *self, float rolloffFactor, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DListener_SetRolloffFactor(self, rolloffFactor, applyFlag);
    return hr;
}
DXM8(DirectSound3DListener8, SetVelocity)(dxif *self, float x, float y, float z, vb_i32 applyFlag)
{
    DXHR hr = dxm_DirectSound3DListener_SetVelocity(self, x, y, z, applyFlag);
    return hr;
}
DXM8(DirectSound3DListener8, CommitDeferredSettings)(dxif *self)
{
    DXHR hr = dxm_DirectSound3DListener_CommitDeferredSettings(self);
    return hr;
}
DXM8(DirectSound3DListener8, GetDirectSoundBuffer)(dxif *self, dxif **retVal)
{
    DXHR hr = dxm_DirectSound3DListener_GetDirectSoundBuffer(self, retVal);
    if (hr >= 0) d8_rewrap(retVal, "DirectSoundPrimaryBuffer8");
    return hr;
}
DXM8(DirectSoundCapture8, GetCaps)(dxif *self, DX8_DSCCAPS *Caps)
{
    DXHR hr = dxm_DirectSoundCapture_GetCaps(self, (DX_DSCCAPS *)Caps);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, GetCaps)(dxif *self, DX8_DSCBCAPS *Caps)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_GetCaps(self, (DX_DSCBCAPS *)Caps);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, GetCurrentPosition)(dxif *self, DX8_DSCURSORS *cursors)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_GetCurrentPosition(self, (DX_DSCURSORS *)cursors);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, GetFormat)(dxif *self, DX8_WAVEFORMATEX *waveformat)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_GetFormat(self, (DX_WAVEFORMATEX *)waveformat);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, GetStatus)(dxif *self, vb_i32 *status)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_GetStatus(self, status);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, Start)(dxif *self, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_start(self, flags);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, Stop)(dxif *self)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_Stop(self);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, ReadBuffer)(dxif *self, vb_i32 Start, vb_i32 Size, void *Buffer, vb_i32 flags)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_ReadBuffer(self, Start, Size, Buffer, flags);
    return hr;
}
DXM8(DirectSoundCaptureBuffer8, SetNotificationPositions)(dxif *self, vb_i32 nElements, vbvar *psa)
{
    DXHR hr = dxm_DirectSoundCaptureBuffer_SetNotificationPositions(self, nElements, psa);
    return hr;
}
DXM8(DirectSoundEnum8, GetGuid)(dxif *self, vb_i32 index, vb_wchar **guid)
{
    DXHR hr = dxm_DirectSoundEnum_GetGuid(self, index, guid);
    return hr;
}
DXM8(DirectSoundEnum8, GetDescription)(dxif *self, vb_i32 index, vb_wchar **guid)
{
    DXHR hr = dxm_DirectSoundEnum_GetDescription(self, index, guid);
    return hr;
}
DXM8(DirectSoundEnum8, GetName)(dxif *self, vb_i32 index, vb_wchar **guid)
{
    DXHR hr = dxm_DirectSoundEnum_GetName(self, index, guid);
    return hr;
}
DXM8(DirectSoundEnum8, GetCount)(dxif *self, vb_i32 *count)
{
    DXHR hr = dxm_DirectSoundEnum_GetCount(self, count);
    return hr;
}
DXM8(DirectMusicLoader8, SetSearchDirectory)(dxif *self, vb_wchar *dir)
{
    DXHR hr = dxm_DirectMusicLoader_SetSearchDirectory(self, dir);
    return hr;
}
DXM8(DirectMusicSegment8, SetStartPoint)(dxif *self, vb_i32 mtStart)
{
    DXHR hr = dxm_DirectMusicSegment_SetStartPoint(self, mtStart);
    return hr;
}
DXM8(DirectMusicSegment8, GetStartPoint)(dxif *self, vb_i32 *pmtStart)
{
    DXHR hr = dxm_DirectMusicSegment_GetStartPoint(self, pmtStart);
    return hr;
}
DXM8(DirectMusicSegment8, SetLoopPoints)(dxif *self, vb_i32 mtStart, vb_i32 mtEnd)
{
    DXHR hr = dxm_DirectMusicSegment_SetLoopPoints(self, mtStart, mtEnd);
    return hr;
}
DXM8(DirectMusicSegment8, GetLoopPointStart)(dxif *self, vb_i32 *pmtStart)
{
    DXHR hr = dxm_DirectMusicSegment_GetLoopPointStart(self, pmtStart);
    return hr;
}
DXM8(DirectMusicSegment8, GetLoopPointEnd)(dxif *self, vb_i32 *pmtEnd)
{
    DXHR hr = dxm_DirectMusicSegment_GetLoopPointEnd(self, pmtEnd);
    return hr;
}
DXM8(DirectMusicSegment8, GetLength)(dxif *self, vb_i32 *pmtLength)
{
    DXHR hr = dxm_DirectMusicSegment_GetLength(self, pmtLength);
    return hr;
}
DXM8(DirectMusicSegment8, SetLength)(dxif *self, vb_i32 mtLength)
{
    DXHR hr = dxm_DirectMusicSegment_SetLength(self, mtLength);
    return hr;
}
DXM8(DirectMusicSegment8, GetRepeats)(dxif *self, vb_i32 *lRepeats)
{
    DXHR hr = dxm_DirectMusicSegment_GetRepeats(self, lRepeats);
    return hr;
}
DXM8(DirectMusicSegment8, SetRepeats)(dxif *self, vb_i32 lRepeats)
{
    DXHR hr = dxm_DirectMusicSegment_SetRepeats(self, lRepeats);
    return hr;
}
DXM8(DirectMusicSegment8, SetAutoDownloadEnable)(dxif *self, vb_i16 b)
{
    DXHR hr = dxm_DirectMusicSegment_SetAutoDownloadEnable(self, b);
    return hr;
}
DXM8(DirectMusicSegment8, SetTempoEnable)(dxif *self, vb_i16 b)
{
    DXHR hr = dxm_DirectMusicSegment_SetTempoEnable(self, b);
    return hr;
}
DXM8(DirectMusicSegment8, SetTimeSigEnable)(dxif *self, vb_i16 b)
{
    DXHR hr = dxm_DirectMusicSegment_SetTimeSigEnable(self, b);
    return hr;
}
DXM8(DirectMusicSegment8, SetStandardMidiFile)(dxif *self)
{
    DXHR hr = dxm_DirectMusicSegment_SetStandardMidiFile(self);
    return hr;
}
DXM8(DirectMusicSegment8, ConnectToCollection)(dxif *self, dxif *c)
{
    DXHR hr = dxm_DirectMusicSegment_ConnectToCollection(self, c);
    return hr;
}
DXM8(DirectMusicStyle8, GetBandName)(dxif *self, vb_i32 index, vb_wchar **name)
{
    DXHR hr = dxm_DirectMusicStyle_GetBandName(self, index, name);
    return hr;
}
DXM8(DirectMusicStyle8, GetBandCount)(dxif *self, vb_i32 *count)
{
    DXHR hr = dxm_DirectMusicStyle_GetBandCount(self, count);
    return hr;
}
DXM8(DirectMusicStyle8, GetMotifName)(dxif *self, vb_i32 index, vb_wchar **name)
{
    DXHR hr = dxm_DirectMusicStyle_GetMotifName(self, index, name);
    return hr;
}
DXM8(DirectMusicStyle8, GetMotifCount)(dxif *self, vb_i32 *count)
{
    DXHR hr = dxm_DirectMusicStyle_GetMotifCount(self, count);
    return hr;
}
DXM8(DirectMusicStyle8, GetTimeSignature)(dxif *self, DX8_DMUS_TIMESIGNATURE *pTimeSig)
{
    DXHR hr = dxm_DirectMusicStyle_GetTimeSignature(self, (DX_DMUS_TIMESIGNATURE *)pTimeSig);
    return hr;
}
DXM8(DirectMusicStyle8, GetTempo)(dxif *self, double *pTempo)
{
    DXHR hr = dxm_DirectMusicStyle_GetTempo(self, pTempo);
    return hr;
}
DXM8(DirectMusicPerformance8, Invalidate)(dxif *self, vb_i32 mtTime, vb_i32 flags)
{
    DXHR hr = dxm_DirectMusicPerformance_Invalidate(self, mtTime, flags);
    return hr;
}
DXM8(DirectMusicPerformance8, IsPlaying)(dxif *self, dxif *segment, dxif *segmentState, vb_i16 *b)
{
    DXHR hr = dxm_DirectMusicPerformance_IsPlaying(self, segment, segmentState, b);
    return hr;
}
DXM8(DirectMusicPerformance8, AddNotificationType)(dxif *self, vb_i32 Type)
{
    DXHR hr = dxm_DirectMusicPerformance_AddNotificationType(self, Type);
    return hr;
}
DXM8(DirectMusicPerformance8, RemoveNotificationType)(dxif *self, vb_i32 Type)
{
    DXHR hr = dxm_DirectMusicPerformance_RemoveNotificationType(self, Type);
    return hr;
}
DXM8(DirectMusicPerformance8, SetNotificationHandle)(dxif *self, vb_i32 hnd)
{
    DXHR hr = dxm_DirectMusicPerformance_SetNotificationHandle(self, hnd);
    return hr;
}
DXM8(DirectMusicPerformance8, MusicToClockTime)(dxif *self, vb_i32 mtTime, vb_i32 *ctTime)
{
    DXHR hr = dxm_DirectMusicPerformance_MusicToClockTime(self, mtTime, ctTime);
    return hr;
}
DXM8(DirectMusicPerformance8, ClockToMusicTime)(dxif *self, vb_i32 ctTime, vb_i32 *mtTime)
{
    DXHR hr = dxm_DirectMusicPerformance_ClockToMusicTime(self, ctTime, mtTime);
    return hr;
}
DXM8(DirectMusicPerformance8, GetMusicTime)(dxif *self, vb_i32 *ret)
{
    DXHR hr = dxm_DirectMusicPerformance_GetMusicTime(self, ret);
    return hr;
}
DXM8(DirectMusicPerformance8, GetClockTime)(dxif *self, vb_i32 *ret)
{
    DXHR hr = dxm_DirectMusicPerformance_GetClockTime(self, ret);
    return hr;
}
DXM8(DirectMusicPerformance8, GetPrepareTime)(dxif *self, vb_i32 *lMilliSeconds)
{
    DXHR hr = dxm_DirectMusicPerformance_GetPrepareTime(self, lMilliSeconds);
    return hr;
}
DXM8(DirectMusicPerformance8, GetBumperLength)(dxif *self, vb_i32 *lMilliSeconds)
{
    DXHR hr = dxm_DirectMusicPerformance_GetBumperLength(self, lMilliSeconds);
    return hr;
}
DXM8(DirectMusicPerformance8, GetLatencyTime)(dxif *self, vb_i32 *ctTime)
{
    DXHR hr = dxm_DirectMusicPerformance_GetLatencyTime(self, ctTime);
    return hr;
}
DXM8(DirectMusicPerformance8, GetQueueTime)(dxif *self, vb_i32 *ctTime)
{
    DXHR hr = dxm_DirectMusicPerformance_GetQueueTime(self, ctTime);
    return hr;
}
DXM8(DirectMusicPerformance8, GetResolvedTime)(dxif *self, vb_i32 ctTime, vb_i32 flags, vb_i32 *ret)
{
    DXHR hr = dxm_DirectMusicPerformance_GetResolvedTime(self, ctTime, flags, ret);
    return hr;
}
DXM8(DirectMusicPerformance8, SetPrepareTime)(dxif *self, vb_i32 lMilliSeconds)
{
    DXHR hr = dxm_DirectMusicPerformance_SetPrepareTime(self, lMilliSeconds);
    return hr;
}
DXM8(DirectMusicPerformance8, SetBumperLength)(dxif *self, vb_i32 lMilliSeconds)
{
    DXHR hr = dxm_DirectMusicPerformance_SetBumperLength(self, lMilliSeconds);
    return hr;
}
DXM8(DirectMusicPerformance8, AdjustTime)(dxif *self, vb_i32 tAmount)
{
    DXHR hr = dxm_DirectMusicPerformance_AdjustTime(self, tAmount);
    return hr;
}
DXM8(DirectMusicPerformance8, SetMasterAutoDownload)(dxif *self, vb_i16 b)
{
    DXHR hr = dxm_DirectMusicPerformance_SetMasterAutoDownload(self, b);
    return hr;
}
DXM8(DirectMusicPerformance8, GetMasterAutoDownload)(dxif *self, vb_i16 *b)
{
    DXHR hr = dxm_DirectMusicPerformance_GetMasterAutoDownload(self, b);
    return hr;
}
DXM8(DirectMusicPerformance8, SetMasterTempo)(dxif *self, float tempo)
{
    DXHR hr = dxm_DirectMusicPerformance_SetMasterTempo(self, tempo);
    return hr;
}
DXM8(DirectMusicPerformance8, GetMasterTempo)(dxif *self, float *tempo)
{
    DXHR hr = dxm_DirectMusicPerformance_GetMasterTempo(self, tempo);
    return hr;
}
DXM8(DirectMusicPerformance8, SetMasterVolume)(dxif *self, vb_i32 vol)
{
    DXHR hr = dxm_DirectMusicPerformance_SetMasterVolume(self, vol);
    return hr;
}
DXM8(DirectMusicPerformance8, GetMasterVolume)(dxif *self, vb_i32 *v)
{
    DXHR hr = dxm_DirectMusicPerformance_GetMasterVolume(self, v);
    return hr;
}
DXM8(DirectMusicPerformance8, SetMasterGrooveLevel)(dxif *self, vb_i16 Level)
{
    DXHR hr = dxm_DirectMusicPerformance_SetMasterGrooveLevel(self, Level);
    return hr;
}
DXM8(DirectMusicPerformance8, GetMasterGrooveLevel)(dxif *self, vb_i16 *Level)
{
    DXHR hr = dxm_DirectMusicPerformance_GetMasterGrooveLevel(self, Level);
    return hr;
}
DXM8(DirectMusicPerformance8, Reset)(dxif *self, vb_i32 resetflags)
{
    DXHR hr = dxm_DirectMusicPerformance_Reset(self, resetflags);
    return hr;
}
DXM8(DirectMusicPerformance8, GetStyle)(dxif *self, vb_i32 mtTime, vb_i32 *mtUntil, dxif **ret)
{
    DXHR hr = dxm_DirectMusicPerformance_GetStyle(self, mtTime, mtUntil, ret);
    if (hr >= 0) d8_rewrap(ret, "DirectMusicStyle8");
    return hr;
}
DXM8(DirectMusicPerformance8, GetChordMap)(dxif *self, vb_i32 mtTime, vb_i32 *mtUntil, dxif **ret)
{
    DXHR hr = dxm_DirectMusicPerformance_GetChordMap(self, mtTime, mtUntil, ret);
    if (hr >= 0) d8_rewrap(ret, "DirectMusicChordMap8");
    return hr;
}
DXM8(DirectMusicPerformance8, GetCommand)(dxif *self, vb_i32 mtTime, vb_i32 *mtUntil, vb_u8 *command)
{
    DXHR hr = dxm_DirectMusicPerformance_GetCommand(self, mtTime, mtUntil, command);
    return hr;
}
DXM8(DirectMusicPerformance8, GetGrooveLevel)(dxif *self, vb_i32 mtTime, vb_i32 *mtUntil, vb_u8 *Level)
{
    DXHR hr = dxm_DirectMusicPerformance_GetGrooveLevel(self, mtTime, mtUntil, Level);
    return hr;
}
DXM8(DirectMusicPerformance8, GetTempo)(dxif *self, vb_i32 mtTime, vb_i32 *mtUntil, double *tempo)
{
    DXHR hr = dxm_DirectMusicPerformance_GetTempo(self, mtTime, mtUntil, tempo);
    return hr;
}
DXM8(DirectMusicPerformance8, GetTimeSig)(dxif *self, vb_i32 mtTime, vb_i32 *mtUntil, DX8_DMUS_TIMESIGNATURE *timeSig)
{
    DXHR hr = dxm_DirectMusicPerformance_GetTimeSig(self, mtTime, mtUntil, (DX_DMUS_TIMESIGNATURE *)timeSig);
    return hr;
}
DXM8(DirectMusicPerformance8, SendNotePMSG)(dxif *self, vb_i32 lTime, vb_i32 flags, vb_i32 channel, DX8_DMUS_NOTE_PMSG *msg)
{
    DXHR hr = dxm_DirectMusicPerformance_SendNotePMSG(self, lTime, flags, channel, (DX_DMUS_NOTE_PMSG *)msg);
    return hr;
}
DXM8(DirectMusicPerformance8, SendMIDIPMSG)(dxif *self, vb_i32 lTime, vb_i32 flags, vb_i32 channel, vb_u8 status, vb_u8 byte1, vb_u8 byte2)
{
    DXHR hr = dxm_DirectMusicPerformance_SendMIDIPMSG(self, lTime, flags, channel, status, byte1, byte2);
    return hr;
}
DXM8(DirectMusicPerformance8, SendPatchPMSG)(dxif *self, vb_i32 lTime, vb_i32 flags, vb_i32 channel, vb_u8 instrument, vb_u8 byte1, vb_u8 byte2)
{
    DXHR hr = dxm_DirectMusicPerformance_SendPatchPMSG(self, lTime, flags, channel, instrument, byte1, byte2);
    return hr;
}
DXM8(DirectMusicPerformance8, SendTempoPMSG)(dxif *self, vb_i32 lTime, vb_i32 flags, double tempo)
{
    DXHR hr = dxm_DirectMusicPerformance_SendTempoPMSG(self, lTime, flags, tempo);
    return hr;
}
DXM8(DirectMusicPerformance8, SendTransposePMSG)(dxif *self, vb_i32 lTime, vb_i32 flags, vb_i32 channel, vb_i16 transpose)
{
    DXHR hr = dxm_DirectMusicPerformance_SendTransposePMSG(self, lTime, flags, channel, transpose);
    return hr;
}
DXM8(DirectMusicPerformance8, SendTimeSigPMSG)(dxif *self, vb_i32 lTime, vb_i32 flags, DX8_DMUS_TIMESIGNATURE *timeSig)
{
    DXHR hr = dxm_DirectMusicPerformance_SendTimeSigPMSG(self, lTime, flags, (DX_DMUS_TIMESIGNATURE *)timeSig);
    return hr;
}
DXM8(DirectMusicSegmentState8, GetRepeats)(dxif *self, vb_i32 *repeats)
{
    DXHR hr = dxm_DirectMusicSegmentState_GetRepeats(self, repeats);
    return hr;
}
DXM8(DirectMusicSegmentState8, GetSeek)(dxif *self, vb_i32 *seek)
{
    DXHR hr = dxm_DirectMusicSegmentState_GetSeek(self, seek);
    return hr;
}
DXM8(DirectMusicSegmentState8, GetStartPoint)(dxif *self, vb_i32 *seek)
{
    DXHR hr = dxm_DirectMusicSegmentState_GetStartPoint(self, seek);
    return hr;
}
DXM8(DirectMusicSegmentState8, GetStartTime)(dxif *self, vb_i32 *seek)
{
    DXHR hr = dxm_DirectMusicSegmentState_GetStartTime(self, seek);
    return hr;
}
DXM8(DirectMusicSegmentState8, GetSegment)(dxif *self, dxif **segment)
{
    DXHR hr = dxm_DirectMusicSegmentState_GetSegment(self, segment);
    if (hr >= 0) d8_rewrap(segment, "DirectMusicSegment8");
    return hr;
}
DXM8(DirectMusicChordMap8, GetScale)(dxif *self, vb_i32 *scale)
{
    DXHR hr = dxm_DirectMusicChordMap_GetScale(self, scale);
    return hr;
}
DXM8(DirectMusicComposer8, AutoTransition)(dxif *self, dxif *performance, dxif *toSeg, vb_i32 lCommand, vb_i32 lFlags, dxif *chordmap, dxif **ppTransSeg)
{
    DXHR hr = dxm_DirectMusicComposer_AutoTransition(self, performance, toSeg, lCommand, lFlags, chordmap, ppTransSeg);
    if (hr >= 0) d8_rewrap(ppTransSeg, "DirectMusicSegment8");
    return hr;
}
DXM8(DirectMusicComposer8, ComposeSegmentFromTemplate)(dxif *self, dxif *style, dxif *templateSeg, vb_i16 activity, dxif *chordmap, dxif **SectionSeg)
{
    DXHR hr = dxm_DirectMusicComposer_ComposeSegmentFromTemplate(self, style, templateSeg, activity, chordmap, SectionSeg);
    if (hr >= 0) d8_rewrap(SectionSeg, "DirectMusicSegment8");
    return hr;
}
DXM8(DirectMusicComposer8, ComposeSegmentFromShape)(dxif *self, dxif *style, vb_i16 numberOfMeasures, vb_i16 shape, vb_i16 activity, vb_i16 bIntro, vb_i16 bEnd, dxif *chordmap, dxif **SectionSeg)
{
    DXHR hr = dxm_DirectMusicComposer_ComposeSegmentFromShape(self, style, numberOfMeasures, shape, activity, bIntro, bEnd, chordmap, SectionSeg);
    if (hr >= 0) d8_rewrap(SectionSeg, "DirectMusicSegment8");
    return hr;
}
DXM8(DirectMusicComposer8, ComposeTransition)(dxif *self, dxif *fromSeg, dxif *toSeg, vb_i32 mtTime, vb_i32 lCommand, vb_i32 lFlags, dxif *chordmap, dxif **SectionSeg)
{
    DXHR hr = dxm_DirectMusicComposer_ComposeTransition(self, fromSeg, toSeg, mtTime, lCommand, lFlags, chordmap, SectionSeg);
    if (hr >= 0) d8_rewrap(SectionSeg, "DirectMusicSegment8");
    return hr;
}
DXM8(DirectMusicComposer8, ComposeTemplateFromShape)(dxif *self, vb_i16 numMeasures, vb_i16 shape, vb_i16 bIntro, vb_i16 bEnd, vb_i16 endLength, dxif **TempSeg)
{
    DXHR hr = dxm_DirectMusicComposer_ComposeTemplateFromShape(self, numMeasures, shape, bIntro, bEnd, endLength, TempSeg);
    if (hr >= 0) d8_rewrap(TempSeg, "DirectMusicSegment8");
    return hr;
}
DXM8(DirectMusicComposer8, ChangeChordMap)(dxif *self, dxif *segment, vb_i16 trackScale, dxif *chordmap)
{
    DXHR hr = dxm_DirectMusicComposer_ChangeChordMap(self, segment, trackScale, chordmap);
    return hr;
}
DXM8(DirectInput8, CreateDevice)(dxif *self, vb_wchar *guid, dxif **dev)
{
    DXHR hr = dxm_DirectInput_CreateDevice(self, guid, dev);
    if (hr >= 0) d8_rewrap(dev, "DirectInputDevice8");
    return hr;
}
DXM8(DirectInput8, GetDeviceStatus)(dxif *self, vb_wchar *guid, vb_i16 *status)
{
    DXHR hr = dxm_DirectInput_GetDeviceStatus(self, guid, status);
    return hr;
}
DXM8(DirectInput8, RunControlPanel)(dxif *self, vb_i32 hwndOwner)
{
    DXHR hr = dxm_DirectInput_RunControlPanel(self, hwndOwner);
    return hr;
}
DXM8(DirectInputDevice8, Acquire)(dxif *self)
{
    DXHR hr = dxm_DirectInputDevice_Acquire(self);
    return hr;
}
DXM8(DirectInputDevice8, GetCapabilities)(dxif *self, DX8_DIDEVCAPS *Caps)
{
    DXHR hr = dxm_DirectInputDevice_GetCapabilities(self, (DX_DIDEVCAPS *)Caps);
    return hr;
}
DXM8(DirectInputDevice8, GetDeviceData)(dxif *self, vbvar *deviceObjectDataArray, vb_i32 flags, vb_i32 *c)
{
    DXHR hr = dxm_DirectInputDevice_GetDeviceData(self, deviceObjectDataArray, flags, c);
    return hr;
}
DXM8(DirectInputDevice8, GetDeviceInfo)(dxif *self, dxif **deviceInstance)
{
    DXHR hr = dxm_DirectInputDevice_GetDeviceInfo(self, deviceInstance);
    if (hr >= 0) d8_rewrap(deviceInstance, "DirectInputDeviceInstance8");
    return hr;
}
DXM8(DirectInputDevice8, GetDeviceStateKeyboard)(dxif *self, DX8_DIKEYBOARDSTATE *state)
{
    DXHR hr = dxm_DirectInputDevice_GetDeviceStateKeyboard(self, (DX_DIKEYBOARDSTATE *)state);
    return hr;
}
DXM8(DirectInputDevice8, GetDeviceStateMouse)(dxif *self, DX8_DIMOUSESTATE *state)
{
    DXHR hr = dxm_DirectInputDevice_GetDeviceStateMouse(self, (DX_DIMOUSESTATE *)state);
    return hr;
}
DXM8(DirectInputDevice8, GetDeviceStateJoystick)(dxif *self, DX8_DIJOYSTATE *state)
{
    DXHR hr = dxm_DirectInputDevice_GetDeviceStateJoystick(self, (DX_DIJOYSTATE *)state);
    return hr;
}
DXM8(DirectInputDevice8, GetDeviceStateJoystick2)(dxif *self, DX8_DIJOYSTATE2 *state)
{
    DXHR hr = dxm_DirectInputDevice_GetDeviceStateJoystick2(self, (DX_DIJOYSTATE2 *)state);
    return hr;
}
DXM8(DirectInputDevice8, GetDeviceState)(dxif *self, vb_i32 cb, void *state)
{
    DXHR hr = dxm_DirectInputDevice_GetDeviceState(self, cb, state);
    return hr;
}
DXM8(DirectInputDevice8, GetProperty)(dxif *self, vb_wchar *guid, void *propertyInfo)
{
    DXHR hr = dxm_DirectInputDevice_GetProperty(self, guid, propertyInfo);
    return hr;
}
DXM8(DirectInputDevice8, RunControlPanel)(dxif *self, vb_i32 hwnd)
{
    DXHR hr = dxm_DirectInputDevice_RunControlPanel(self, hwnd);
    return hr;
}
DXM8(DirectInputDevice8, SetCooperativeLevel)(dxif *self, vb_i32 hwnd, vb_i32 flags)
{
    DXHR hr = dxm_DirectInputDevice_SetCooperativeLevel(self, hwnd, flags);
    return hr;
}
DXM8(DirectInputDevice8, SetCommonDataFormat)(dxif *self, vb_i32 Format)
{
    DXHR hr = dxm_DirectInputDevice_SetCommonDataFormat(self, Format);
    return hr;
}
DXM8(DirectInputDevice8, SetEventNotification)(dxif *self, vb_i32 hEvent)
{
    DXHR hr = dxm_DirectInputDevice_SetEventNotification(self, hEvent);
    return hr;
}
DXM8(DirectInputDevice8, SetProperty)(dxif *self, vb_wchar *guid, void *propertyInfo)
{
    DXHR hr = dxm_DirectInputDevice_SetProperty(self, guid, propertyInfo);
    return hr;
}
DXM8(DirectInputDevice8, Unacquire)(dxif *self)
{
    DXHR hr = dxm_DirectInputDevice_Unacquire(self);
    return hr;
}
DXM8(DirectInputDevice8, Poll)(dxif *self)
{
    DXHR hr = dxm_DirectInputDevice_Poll(self);
    return hr;
}
DXM8(DirectInputDevice8, GetForceFeedbackState)(dxif *self, vb_i32 *state)
{
    DXHR hr = dxm_DirectInputDevice_GetForceFeedbackState(self, state);
    return hr;
}
DXM8(DirectInputDeviceInstance8, GetGuidInstance)(dxif *self, vb_wchar **ret)
{
    DXHR hr = dxm_DirectInputDeviceInstance_GetGuidInstance(self, ret);
    return hr;
}
DXM8(DirectInputDeviceInstance8, GetGuidProduct)(dxif *self, vb_wchar **ret)
{
    DXHR hr = dxm_DirectInputDeviceInstance_GetGuidProduct(self, ret);
    return hr;
}
DXM8(DirectInputDeviceInstance8, GetProductName)(dxif *self, vb_wchar **ret)
{
    DXHR hr = dxm_DirectInputDeviceInstance_GetProductName(self, ret);
    return hr;
}
DXM8(DirectInputDeviceInstance8, GetInstanceName)(dxif *self, vb_wchar **ret)
{
    DXHR hr = dxm_DirectInputDeviceInstance_GetInstanceName(self, ret);
    return hr;
}
DXM8(DirectInputDeviceInstance8, GetGuidFFDriver)(dxif *self, vb_wchar **ret)
{
    DXHR hr = dxm_DirectInputDeviceInstance_GetGuidFFDriver(self, ret);
    return hr;
}
DXM8(DirectInputDeviceInstance8, GetUsagePage)(dxif *self, vb_i16 *ret)
{
    DXHR hr = dxm_DirectInputDeviceInstance_GetUsagePage(self, ret);
    return hr;
}
DXM8(DirectInputDeviceInstance8, GetUsage)(dxif *self, vb_i16 *ret)
{
    DXHR hr = dxm_DirectInputDeviceInstance_GetUsage(self, ret);
    return hr;
}
DXM8(DirectInputEnumDevices8, GetItem)(dxif *self, vb_i32 index, dxif **info)
{
    DXHR hr = dxm_DirectInputEnumDevices_GetItem(self, index, info);
    if (hr >= 0) d8_rewrap(info, "DirectInputDeviceInstance8");
    return hr;
}
DXM8(DirectInputEnumDevices8, GetCount)(dxif *self, vb_i32 *count)
{
    DXHR hr = dxm_DirectInputEnumDevices_GetCount(self, count);
    return hr;
}
