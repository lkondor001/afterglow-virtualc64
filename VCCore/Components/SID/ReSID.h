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

#pragma once

#include "SIDTypes.h"
#include "SubComponent.h"
#include "AudioPort.h"
#include "sid.hpp"      // Changed for Afterglow (MPL 2): its own sound chip instead of reSID

namespace vc64 {

/* A wrapper around the sound chip. It keeps the name ReSID, so that nothing else has to change. */

class ReSID final : public SubComponent {

    friend class SID;
    
    Descriptions descriptions = {{

        .name           = "ReSID",
        .description    = "ReSID Backend",
        .shell          = "resid"
    }};

    Options options = {

    };
    
    // The sound chip
    afterglow::Sid *sid;
    
    // Result of the latest inspection

private:
    
    // What the chip remembers, as plain bytes
    u8 st[sizeof(afterglow::Sid::State)] = { };

    // The emulated chip model
    SIDRevision model = SIDRevision(0);

    // Clock frequency
    u32 clockFrequency = 0;

    // Sample rate (usually set to 44.1 kHz or 48.0 kHz)
    double sampleRate = 0;

    // Sampling method
    SamplingMethod samplingMethod = SamplingMethod(0);

    // Tells the chip all of the settings below
    void apply();

    // Switches filter emulation on or off
    bool emulateFilter = true;

    
    //
    // Methods
    //
    
public:
    
    ReSID(C64 &ref, isize id);
    ~ReSID();

    ReSID& operator= (const ReSID& other) {

        sid->state(other.sid->state());
        CLONE(model)
        CLONE(clockFrequency)
        CLONE(samplingMethod)
        CLONE(emulateFilter)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T>
    void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << st

        << model
        << clockFrequency
        << samplingMethod
        << emulateFilter;
    }
    
    void operator << (SerResetter &worker) override { serialize(worker); }
    void operator << (SerChecker &worker) override { }
    void operator << (SerCounter &worker) override { serialize(worker); }
    void operator << (SerReader &worker) override;
    void operator << (SerWriter &worker) override;


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _didReset(bool hard) override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<SIDInfo> info = utl::Backed<SIDInfo>([this] { return cacheInfo(); });

    SIDInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }
    

    //
    // Configuring
    //
    
public:
    
    u32 getClockFrequency() const;
    void setClockFrequency(u32 frequency);
    
    SIDRevision getRevision() const;
    void setRevision(SIDRevision m);
    
    double getSampleRate() const { return sampleRate; }
    void setSampleRate(double rate);
    
    bool getAudioFilter() const { return emulateFilter; }
    void setAudioFilter(bool enable);
    
    SamplingMethod getSamplingMethod() const;
    void setSamplingMethod(SamplingMethod value);
    
    
    //
    // Analyzing
    //

private:
    
    void _dump(Category category, std::ostream &os) const override;
    

    //
    // Accessing
    //
    
public:

    // Reads or writes a SID register
    u8 peek(u16 addr);
    void poke(u16 addr, u8 value);

    
    //
    // Emulating
    //
    
    /* Runs SID for the specified amount of CPU cycles. The generated sound
     * samples are written into the provided ring buffer. The fuction returns
     * the number of written audio samples.
     */
    isize executeCycles(isize numCycles, SampleStream &stream);
    isize executeCycles(isize numCycles);
};

}
