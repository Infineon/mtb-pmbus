# (c) 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG.
# SPDX-License-Identifier: Apache-2.0
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

proc const {name value} {
    uplevel 1 [list set $name $value]
    uplevel 1 [list trace var $name w {error constant}]
}

const ID_SLAVE "Slave"
const ID_MASTER "Master"

const I2C_DATA_RATE_STD   100000
const I2C_DATA_RATE_FST   400000
const I2C_DATA_RATE_FSTP 1000000

const I2C_MASTER_STD_CLK_MIN_HZ 1550000
const I2C_MASTER_STD_CLK_MAX_HZ 3200000
const I2C_MASTER_STD_SCL_LOW  5000
const I2C_MASTER_STD_SCL_HIGH 5000

const I2C_MASTER_FST_CLK_MIN_HZ  7820000
const I2C_MASTER_FST_CLK_MAX_HZ 10000000
const I2C_MASTER_FST_SCL_LOW  1600
const I2C_MASTER_FST_SCL_HIGH 900

const I2C_MASTER_FSTP_CLK_MIN_HZ 14320000
const I2C_MASTER_FSTP_CLK_MAX_HZ 25800000
const I2C_MASTER_FSTP_SCL_LOW  620
const I2C_MASTER_FSTP_SCL_HIGH 380

const I2C_PHASE_MAX 16
const I2C_DUTY_CYCLE_MAX 32

set channelName stdout
if {[chan names ModusToolbox] eq "ModusToolbox"} {
    set channelName ModusToolbox
}

proc output_results {lowPhase highPhase enableMedian} {
    puts $::channelName "param:lowOversample=$lowPhase"
    puts $::channelName "param:highOversample=$highPhase"
    puts $::channelName "param:digitalFilter=[expr {$enableMedian ? "true" : "false"}]"
}

proc solve_master {dataRateHz scbClockHz} {
    set enableMedian false

    if {$dataRateHz == 0} {
        return
    } elseif {$dataRateHz <= $::I2C_DATA_RATE_STD} {
        set minClockHz $::I2C_MASTER_STD_CLK_MIN_HZ
        set maxClockHz $::I2C_MASTER_STD_CLK_MAX_HZ
        set sclLow $::I2C_MASTER_STD_SCL_LOW
        set sclHigh $::I2C_MASTER_STD_SCL_HIGH
    } elseif {$dataRateHz <= $::I2C_DATA_RATE_FST} {
        set minClockHz $::I2C_MASTER_FST_CLK_MIN_HZ
        set maxClockHz $::I2C_MASTER_FST_CLK_MAX_HZ
        set sclLow $::I2C_MASTER_FST_SCL_LOW
        set sclHigh $::I2C_MASTER_FST_SCL_HIGH
    } elseif {$dataRateHz <= $::I2C_DATA_RATE_FSTP} {
        set minClockHz $::I2C_MASTER_FSTP_CLK_MIN_HZ
        set maxClockHz $::I2C_MASTER_FSTP_CLK_MAX_HZ
        set sclLow $::I2C_MASTER_FSTP_SCL_LOW
        set sclHigh $::I2C_MASTER_FSTP_SCL_HIGH
    } else {
        output_results 0 0 $enableMedian
        return
    }

    if {$scbClockHz < $minClockHz || $scbClockHz > $maxClockHz} {
        output_results 0 0 $enableMedian
        return
    }
    if {$dataRateHz > $::I2C_DATA_RATE_FST} {
        set enableMedian true
    }

    set period [expr {1000000000 / $scbClockHz}]
    set lowPhase [expr {$sclLow / $period}]
    if {($period * $lowPhase) < $sclLow} {
        incr lowPhase
    }
    if {$lowPhase > $::I2C_PHASE_MAX} {
        set lowPhase $::I2C_PHASE_MAX
    }

    set updateLowPhase [expr {$lowPhase < $::I2C_PHASE_MAX}]
    set highPhase [expr {$sclHigh / $period}]
    if {($period * $highPhase) < $sclHigh} {
        incr highPhase
    }
    if {$highPhase > $::I2C_PHASE_MAX} {
        set highPhase $::I2C_PHASE_MAX
    }

    set actualDataRateHz [expr {$scbClockHz / ($lowPhase + $highPhase)}]
    while {($actualDataRateHz > $dataRateHz) && (($lowPhase + $highPhase) < $::I2C_DUTY_CYCLE_MAX)} {
        if {$updateLowPhase && ($lowPhase < $::I2C_PHASE_MAX)} {
            incr lowPhase
            set updateLowPhase false
        } elseif {$highPhase < $::I2C_PHASE_MAX} {
            incr highPhase
            set updateLowPhase [expr {$lowPhase < $::I2C_PHASE_MAX}]
        }
        set actualDataRateHz [expr {$scbClockHz / ($lowPhase + $highPhase)}]
    }

    output_results $lowPhase $highPhase $enableMedian
}

if {$argc != 3} {
    error "PMBus I2C data rate solver requires mode, data rate, and SCB clock arguments."
}

set mode [lindex $argv 0]
set dataRateHz [lindex $argv 1]
set scbClockHz [lindex $argv 2]

if {![string is integer $dataRateHz] || ![string is integer $scbClockHz]} {
    error "I2C data rate and SCB clock arguments must be integers."
}

if {[string equal -nocase $mode $ID_SLAVE]} {
    output_results 0 0 false
} elseif {[string equal -nocase $mode $ID_MASTER]} {
    solve_master $dataRateHz $scbClockHz
} else {
    error "Unsupported I2C mode: $mode."
}
