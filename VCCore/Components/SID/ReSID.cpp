// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#include "vcconfig.h"
#include "ReSID.h"
#include "C64.h"
#include <cstring>       // Changed for Afterglow (MPL 2): drives its own sound chip instead of reSID

namespace vc64 {

ReSID::ReSID(C64 &ref, isize id) : SubComponent(ref, id)
{
    model = SIDRevision::MOS_6581;
    emulateFilter = true;
    sampleRate = 44100;

    sid = new afterglow::Sid();
    apply();
}

ReSID::~ReSID()
{
    delete sid;
}

void
ReSID::_didReset(bool hard)
{
    // Resetting reSID is done by creating a new reSID object. We don't call
    // reSID::reset() because it only performs a soft reset.

    delete sid;
    sid = new afterglow::Sid();
    apply();
}

void
ReSID::apply()
{
    sid->model(model == SIDRevision::MOS_6581 ? afterglow::Sid::MOS6581 : afterglow::Sid::MOS8580);
    if (clockFrequency) sid->clockRate(clockFrequency);
    if (sampleRate) sid->sampleRate(sampleRate);
    sid->filter(emulateFilter);
}

void ReSID::_dump(Category category, std::ostream &os) const { }

void
ReSID::operator << (SerReader &worker)
{
    serialize(worker);
    afterglow::Sid::State s; std::memcpy(&s, st, sizeof s); sid->state(s); apply();
}

void
ReSID::operator << (SerWriter &worker)
{
    std::memcpy(st, &sid->state(), sizeof st);
    serialize(worker);
}

SIDInfo
ReSID::cacheInfo() const
{
    SIDInfo result = { };

    {   SYNCHRONIZED

        auto state = sid->state();
        u8 *reg = state.reg;

        result.volume = reg[0x18] & 0xF;
        result.filterModeBits = reg[0x18] & 0xF0;
        result.filterType = reg[0x18] & 0x70;
        result.filterCutoff = u16(reg[0x16] << 3 | (reg[0x15] & 0x07));
        result.filterResonance = reg[0x17] >> 4;
        result.filterEnableBits = reg[0x17] & 0x0F;

        for (isize i = 0; i < 3; i++, reg += 7) {

            for (isize j = 0; j < 7; j++) result.voice[i].reg[j] = reg[j];
            result.voice[i].frequency = HI_LO(reg[0x1], reg[0x0]);
            result.voice[i].pulseWidth = u16((reg[0x3] & 0xF) << 8 | reg[0x02]);
            result.voice[i].waveform = reg[0x4] & 0xF0;
            result.voice[i].ringMod = (reg[0x4] & 0x4) != 0;
            result.voice[i].hardSync = (reg[0x4] & 0x2) != 0;
            result.voice[i].gateBit = (reg[0x4] & 0x1) != 0;
            result.voice[i].testBit = (reg[0x4] & 0x8) != 0;
            result.voice[i].attackRate = reg[0x5] >> 4;
            result.voice[i].decayRate = reg[0x5] & 0xF;
            result.voice[i].sustainRate = reg[0x6] >> 4;
            result.voice[i].releaseRate = reg[0x6] & 0xF;
        }
    }

    return result;
}

u32
ReSID::getClockFrequency() const
{
    return clockFrequency;
}

void
ReSID::setClockFrequency(u32 frequency)
{
    if (clockFrequency != frequency) {

        clockFrequency = frequency;
        apply();
        logmsg(LOG_SID, "Setting clock frequency to %d\n", frequency);
    }

}

SIDRevision
ReSID::getRevision() const
{
    return model;
}

void
ReSID::setRevision(SIDRevision revision)
{
    assert(SIDRevisionEnum::isValid(revision));

    if (model != revision) {

        model = revision;
        apply();
        logmsg(LOG_SID, "Emulating SID revision %s.\n", SIDRevisionEnum::key(revision));
    }

}

void
ReSID::setSampleRate(double value)
{
    if (sampleRate != value) {

        sampleRate = value;
        apply();
        logmsg(LOG_SID, "Setting sample rate to %f samples per second\n", sampleRate);
    }
}

void 
ReSID::setAudioFilter(bool value)
{
    if (emulateFilter != value) {

        emulateFilter = value;
        apply();

        logmsg(LOG_SID, "%s audio filter emulation.\n", value ? "Enabling" : "Disabling");
    }
}

SamplingMethod
ReSID::getSamplingMethod() const
{
    return samplingMethod;
}

void 
ReSID::setSamplingMethod(SamplingMethod value)
{
    if (samplingMethod != value) {
        
        switch(value) {
            case SamplingMethod::FAST:
                logmsg(LOG_SID, "Using sampling method SAMPLE_FAST.\n");
                break;
            case SamplingMethod::INTERPOLATE:
                logmsg(LOG_SID, "Using sampling method SAMPLE_INTERPOLATE.\n");
                break;
            case SamplingMethod::RESAMPLE:
                logmsg(LOG_SID, "Using sampling method SAMPLE_RESAMPLE.\n");
                break;
            case SamplingMethod::RESAMPLE_FASTMEM:
                logmsg(LOG_WARN, "SAMPLE_RESAMPLE_FASTMEM not supported. Using SAMPLE_INTERPOLATE.\n");
                value = SamplingMethod::INTERPOLATE;
                break;
            default:
                logmsg(LOG_WARN, "Unknown sampling method: %ld\n", (long)value);
        }

        samplingMethod = value;
        apply();
    }

}

u8
ReSID::peek(u16 addr)
{	
    return sid->read(u8(addr));
}

void 
ReSID::poke(u16 addr, u8 value)
{
    sid->write(u8(addr), value);
}

isize
ReSID::executeCycles(isize numCycles, SampleStream &stream)
{
    static thread_local float buf[4096];
    if (numCycles > PAL::CYCLES_PER_SECOND / 25) numCycles = PAL::CYCLES_PER_SECOND / 25;
    isize samples = sid->run(int(numCycles), buf, 4096);

    // Check for a buffer overflow
    if (unlikely(samples > stream.free())) {
        logmsg(LOG_WARN, "SID %ld: SAMPLE BUFFER OVERFLOW", objid);
        stream.clear();
    }
    
    // Write samples into ringbuffer
    if (samples) { for (isize i = 0; i < samples; i++) stream.write(short(buf[i] * 32767)); }
    
    return samples;
}

}
