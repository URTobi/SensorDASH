#pragma once
#include <stdint.h>
enum class SdState : uint32_t {
    Unavailable, Ready, Writing, Error, PinError, MountError, NoCard,
    FileError, RamError, WorkerError
};
inline bool sdOperational(SdState state){
    // Error ist ein Schreibfehler im bereits gestarteten Worker, mit Retry.
    return state==SdState::Ready || state==SdState::Writing || state==SdState::Error;
}
enum class HistoryState : uint32_t { Idle, Loading, Ready, Error, Cancelled };
enum class EjectState : uint32_t { None, Requested, Flushing, Failed, Safe };
struct LogInfo {
    SdState sd;
    HistoryState history;
    uint32_t pending,written,dropped,progress;
    uint8_t busBits; // Busmodus beim Start, 1 oder 4
    EjectState eject;
};

inline bool sdCanOperate(const LogInfo& info){
    return info.eject==EjectState::None && sdOperational(info.sd);
}
inline bool sdCanEject(const LogInfo& info){
    return sdCanOperate(info) || info.eject==EjectState::Failed;
}
