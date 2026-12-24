param(
    [string]$Zig,
    [switch]$BenchCurrentDisplay,
    [switch]$BenchLowSidePulse,
    [switch]$BenchIsolatedPa6,
    [switch]$BenchIsolatedPa6Wide,
    [switch]$BenchFirstTransfer,
    [switch]$BenchTransferBurst,
    [switch]$BenchTransferBurstFast,
    [switch]$BenchLowVoltageRegulation,
    [switch]$BenchCanTelemetry,
    [switch]$BenchOneVolt,
    [switch]$BenchBatteryOutput,
    [switch]$BenchBatteryOutputFiveVolt,
    [switch]$BenchBatteryOutputContinuous,
    [switch]$BenchBatteryOutputEightVolt,
    [switch]$BenchBatteryOutputTenVolt,
    [switch]$BenchBatteryOutputTenVoltProtected,
    [switch]$BenchBatteryOutputEighteenVoltProtected,
    [switch]$BenchBatteryOutputEighteenVoltScope,
    [switch]$BenchBoost52V,
    [switch]$BenchBoost52VStep,
    [switch]$BenchBoost52VCan4,
    [switch]$BenchBoost52VTiming5,
    [switch]$BenchBoost52VCan6,
    [switch]$BenchBoost52VEnergy7,
    [switch]$BenchBoost52VWidth8,
    [switch]$BenchBoost52VResume9,
    [switch]$BenchBoost52VTrial10,
    [switch]$BenchBoost52VMatched11,
    [switch]$BenchBoost52VLimit12,
    [switch]$BenchBoost52VStandalone13,
    [switch]$BenchBoost52VStep14,
    [switch]$BenchBoost52VRestore15,
    [switch]$BenchBoost44VCv16,
    [switch]$BenchBoost46VCv17,
    [switch]$BenchBoost46VCv18,
    [switch]$BenchBoost46VCv19,
    [switch]$BenchBoost52VCv20,
    [switch]$BenchBoost52VWidth21,
    [switch]$BenchBoost52VCv22,
    [switch]$BenchBoost52VCal23,
    [switch]$BenchBoost52VContinuous24,
    [switch]$BenchBoost52VStable25,
    [switch]$BenchBoost52VNoLoad26,
    [switch]$BenchBoost52VLoad27,
    [switch]$BenchBoost52VLoad28,
    [switch]$BenchBoost52VFeedback29,
    [switch]$ChargerShadow30,
    [switch]$Scope31,
    [switch]$Scope32,
    [switch]$Bench33,
    [switch]$Bench34,
    [switch]$Bench35,
    [switch]$Bench36,
    [switch]$Bench37,
    [switch]$Bench38,
    [switch]$Bench39,
    [switch]$Replay63,
    [switch]$Bench70,
    [switch]$Bench69,
    [switch]$Bench68,
    [switch]$Bench67,
    [switch]$Bench66,
    [switch]$Bench65,
    [switch]$Bench64,
    [switch]$Bench62,
    [switch]$Bench61,
    [switch]$Bench60,
    [switch]$Bench59,
    [switch]$Bench58,
    [switch]$Bench57,
    [switch]$Solar57,
    [switch]$Bench56,
    [switch]$Bench55,
    [switch]$Bench54,
    [switch]$Solar54,
    [switch]$Bench53,
    [switch]$Bench52,
    [switch]$Solar52,
    [switch]$Bench51,
    [switch]$Bench50,
    [switch]$Bench49,
    [switch]$Bench48,
    [switch]$Bench47,
    [switch]$Bench46,
    [switch]$Bench45,
    [switch]$Bench44,
    [switch]$Bench43,
    [switch]$Bench42,
    [switch]$Bench41,
    [switch]$Bench40
)

$ErrorActionPreference = "Stop"
if ($Bench51) { $Bench50=$true }
if ($Bench50) { $Bench49=$true }
if ($Bench49) { $Bench48=$true }
if ($Bench48) { $Bench47=$true }
if ($Bench47) { $Bench46=$true }
if ($Bench46) { $Bench45=$true }
if ($Bench45) { $Bench44=$true }
if ($Bench44) { $Bench43=$true }
if ($Bench43) { $Bench42=$true }
if ($Bench42) { $Bench41=$true }
if ($Bench41) { $Bench40=$true }
if ($Bench40) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench51","Bench50","Bench49","Bench48","Bench47","Bench46","Bench45","Bench44","Bench43","Bench42","Bench41","Bench40","Zig")) { throw "Use a single bench version" }
    }
    $Bench39 = $true
} elseif ($Bench39) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench39","Zig")) { throw "Use Bench39 alone" }
    }
}
if ($Bench39) { $BenchBoost52VFeedback29 = $true }
if ($Bench38) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench38","Zig")) { throw "Use Bench38 alone" }
    }
    $BenchBoost52VFeedback29 = $true
}
if ($Bench37) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench37","Zig")) { throw "Use Bench37 alone" }
    }
    $BenchBoost52VFeedback29 = $true
}
if ($Bench36) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench36","Zig")) { throw "Use Bench36 alone" }
    }
    $BenchBoost52VFeedback29 = $true
}
if ($Bench35) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench35","Zig")) { throw "Use Bench35 alone" }
    }
    $BenchBoost52VFeedback29 = $true
}
if ($Bench34) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench34","Zig")) { throw "Use Bench34 alone" }
    }
    $BenchBoost52VFeedback29 = $true
}
if ($Bench33) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -notin @("Bench33","Zig")) { throw "Use Bench33 alone" }
    }
    $BenchBoost52VNoLoad26 = $true
}
if ($Scope31) { $ChargerShadow30 = $true }
if ($Scope32) {
    if ($Scope31 -or $ChargerShadow30) { throw "Use Scope32 alone" }
    $ChargerShadow30 = $true
}
if ($ChargerShadow30) {
    foreach ($mode in $PSBoundParameters.Keys) {
        if ($mode -like "Bench*") { throw "Shadow 30 cannot be combined with bench modes." }
    }
    $BenchBoost52VResume9 = $true
}
if (-not $Zig) {
    $installedZig = Get-Command zig -CommandType Application -ErrorAction SilentlyContinue |
        Select-Object -First 1
    $localZig = Join-Path $env:TEMP "mppt-zig16/ziglang/zig.exe"
    if ($installedZig) {
        $Zig = $installedZig.Source
    }
    elseif (Test-Path -LiteralPath $localZig -PathType Leaf) {
        $Zig = $localZig
    }
    else {
        throw "Zig 0.16.0 was not found. Add its directory to PATH or pass -Zig with the full path to zig.exe."
    }
}
Push-Location -LiteralPath $PSScriptRoot
try {
    $output = "build/mppt_rev2"
    $defines = @()
    if ($BenchCurrentDisplay) {
        $output = "build/mppt_rev2_current_bench"
        $defines = @("-DMPPT_BENCH_CURRENT_DISPLAY")
    }
    if ($BenchLowSidePulse) {
        if ($BenchCurrentDisplay) { throw "Select one bench mode per build." }
        $output = "build/mppt_rev2_low_side_pulse"
        $defines = @("-DMPPT_BENCH_LOW_SIDE_PULSE")
    }
    if ($BenchIsolatedPa6 -or $BenchIsolatedPa6Wide) {
        if ($BenchCurrentDisplay -or $BenchLowSidePulse) {
            throw "Select one bench mode per build."
        }
        $output = "build/mppt_rev2_isolated_pa6"
        $defines = @("-DMPPT_BENCH_ISOLATED_PA6")
        if ($BenchIsolatedPa6Wide) {
            $output = "build/mppt_rev2_isolated_pa6_wide"
            $defines += "-DMPPT_BENCH_ISOLATED_PA6_WIDE"
        }
    }
    New-Item -ItemType Directory -Path build -Force | Out-Null
    if ($BenchFirstTransfer -or $BenchTransferBurst -or $BenchTransferBurstFast) {
        if ($defines.Count -ne 0) { throw "Select one bench mode per build." }
        $output = "build/mppt_rev2_first_transfer"
        $defines = @("-DMPPT_BENCH_FIRST_TRANSFER")
        if ($BenchTransferBurst -or $BenchTransferBurstFast) {
            $output = "build/mppt_rev2_transfer_burst"
            $defines += "-DMPPT_BENCH_TRANSFER_BURST"
        }
        if ($BenchTransferBurstFast) {
            $output = "build/mppt_rev2_transfer_burst_fast"
            $defines += "-DMPPT_BENCH_TRANSFER_BURST_FAST"
        }
    }
    if ($BenchLowVoltageRegulation -or $BenchCanTelemetry -or $BenchOneVolt -or
        $BenchBatteryOutput -or $BenchBatteryOutputFiveVolt -or
        $BenchBatteryOutputContinuous -or $BenchBatteryOutputEightVolt) {
        if ($defines.Count -ne 0) { throw "Select one bench mode per build." }
        $output = "build/mppt_rev2_low_voltage_regulation"
        $defines = @("-DMPPT_BENCH_FIRST_TRANSFER", "-DMPPT_BENCH_LOW_VOLTAGE_REGULATION")
        if ($BenchOneVolt) {
            if ($BenchLowVoltageRegulation -or $BenchCanTelemetry) {
                throw "Select one bench mode per build."
            }
            $output = "build/mppt_rev2_one_volt"
            $defines += "-DMPPT_BENCH_ONE_VOLT"
        }
        if ($BenchBatteryOutput -or $BenchBatteryOutputFiveVolt -or
            $BenchBatteryOutputContinuous -or $BenchBatteryOutputEightVolt) {
            if ($BenchLowVoltageRegulation -or $BenchCanTelemetry -or $BenchOneVolt) {
                throw "Select one bench mode per build."
            }
            $output = "build/mppt_rev2_battery_output"
            $defines += "-DMPPT_BENCH_BATTERY_OUTPUT"
            if ($BenchBatteryOutputFiveVolt -or $BenchBatteryOutputContinuous -or $BenchBatteryOutputEightVolt) {
                if ($BenchBatteryOutput) { throw "Select one bench mode per build." }
                $output = "build/mppt_rev2_battery_output_5v"
                $defines += "-DMPPT_BENCH_BATTERY_OUTPUT_5V"
            }
            if ($BenchBatteryOutputContinuous) {
                if ($BenchBatteryOutputFiveVolt) { throw "Select one bench mode per build." }
                $output = "build/mppt_rev2_battery_output_continuous"
                $defines += "-DMPPT_BENCH_BATTERY_OUTPUT_CONTINUOUS"
            }
            if ($BenchBatteryOutputEightVolt) {
                if ($BenchBatteryOutputFiveVolt -or $BenchBatteryOutputContinuous) {
                    throw "Select one bench mode per build."
                }
                $output = "build/mppt_rev2_battery_output_8v"
                $defines += "-DMPPT_BENCH_BATTERY_OUTPUT_8V"
            }
        }
        if ($BenchCanTelemetry) {
            $output = "build/mppt_rev2_can_telemetry"
            $defines += "-DMPPT_BENCH_CAN_TELEMETRY_ONLY"
        }
    }
    if ($BenchBatteryOutputTenVolt -or $BenchBatteryOutputTenVoltProtected -or
        $BenchBatteryOutputEighteenVoltProtected -or $BenchBatteryOutputEighteenVoltScope) {
        if ($defines.Count -ne 0) { throw "Select one bench mode per build." }
        $output = "build/mppt_rev2_battery_output_10v"
        $defines = @("-DMPPT_BENCH_FIRST_TRANSFER", "-DMPPT_BENCH_LOW_VOLTAGE_REGULATION",
                     "-DMPPT_BENCH_BATTERY_OUTPUT", "-DMPPT_BENCH_BATTERY_OUTPUT_5V",
                     "-DMPPT_BENCH_BATTERY_OUTPUT_CONTINUOUS", "-DMPPT_BENCH_BATTERY_OUTPUT_10V")
        if ($BenchBatteryOutputTenVoltProtected -or $BenchBatteryOutputEighteenVoltProtected -or
            $BenchBatteryOutputEighteenVoltScope) {
            if ($BenchBatteryOutputTenVolt) { throw "Select one bench mode per build." }
            $output += "_protected"
            $defines += "-DMPPT_BENCH_PROTECTION"
        }
        if ($BenchBatteryOutputEighteenVoltProtected -or $BenchBatteryOutputEighteenVoltScope) {
            if ($BenchBatteryOutputTenVoltProtected) { throw "Select one bench mode per build." }
            $output = "build/mppt_rev2_battery_output_18v_protected"
            $defines += "-DMPPT_BENCH_BATTERY_OUTPUT_18V"
        }
        if ($BenchBatteryOutputEighteenVoltScope) {
            if ($BenchBatteryOutputEighteenVoltProtected) { throw "Select one bench mode per build." }
            $output = "build/mppt_rev2_battery_output_18v_scope"
            $defines += "-DMPPT_BENCH_SCOPE_CAPTURE"
        }
    }
    if ($BenchBoost52VFeedback29) {
        if ($BenchBoost52VLoad28) { throw "Select one bench mode per build." }
        $BenchBoost52VLoad28 = $true
    }
    if ($BenchBoost52VLoad28) {
        if ($BenchBoost52VLoad27) { throw "Select one bench mode per build." }
        $BenchBoost52VLoad27 = $true
    }
    if ($BenchBoost52VLoad27) {
        if ($BenchBoost52VNoLoad26) { throw "Select one bench mode per build." }
        $BenchBoost52VNoLoad26 = $true
    }
    if ($BenchBoost52VNoLoad26) {
        if ($BenchBoost52VStable25) { throw "Select one bench mode per build." }
        $BenchBoost52VStable25 = $true
    }
    if ($BenchBoost52VStable25) {
        if ($BenchBoost52VContinuous24) { throw "Select one bench mode per build." }
        $BenchBoost52VContinuous24 = $true
    }
    if ($BenchBoost52VContinuous24) {
        if ($BenchBoost52VCal23) { throw "Select one bench mode per build." }
        $BenchBoost52VCal23 = $true
    }
    if ($BenchBoost52VCal23) {
        if ($BenchBoost52VCv22) { throw "Select one bench mode per build." }
        $BenchBoost52VCv22 = $true
    }
    if ($BenchBoost52VCv22) {
        if ($BenchBoost52VCv20 -or $BenchBoost52VWidth21) { throw "Select one bench mode per build." }
        $BenchBoost52VCv20 = $true
    }
    if ($BenchBoost52VWidth21) {
        if ($BenchBoost52VCv20) { throw "Select one bench mode per build." }
        $BenchBoost52VCv20 = $true
    }
    if ($BenchBoost52VCv20) {
        if ($BenchBoost46VCv19) { throw "Select one bench mode per build." }
        $BenchBoost46VCv19 = $true
    }
    if ($BenchBoost46VCv19) {
        if ($BenchBoost46VCv17 -or $BenchBoost46VCv18) { throw "Select one bench mode per build." }
        $BenchBoost46VCv17 = $true
    }
    if ($BenchBoost46VCv18) {
        if ($BenchBoost46VCv17) { throw "Select one bench mode per build." }
        $BenchBoost46VCv17 = $true
    }
    if ($BenchBoost46VCv17) {
        if ($BenchBoost44VCv16) { throw "Select one bench mode per build." }
        $BenchBoost44VCv16 = $true
    }
    if ($BenchBoost44VCv16) {
        if ($BenchBoost52VRestore15) { throw "Select one bench mode per build." }
        $BenchBoost52VRestore15 = $true
    }
    if ($BenchBoost52VRestore15) {
        if ($BenchBoost52VStandalone13) { throw "Select one bench mode per build." }
        $BenchBoost52VStandalone13 = $true
    }
    if ($BenchBoost52VStep14) {
        if ($BenchBoost52VStandalone13) { throw "Select one bench mode per build." }
        $BenchBoost52VStandalone13 = $true
    }
    if ($BenchBoost52VStandalone13) {
        if ($BenchBoost52VLimit12) { throw "Select one bench mode per build." }
        $BenchBoost52VLimit12 = $true
    }
    if ($BenchBoost52VLimit12) {
        if ($BenchBoost52VResume9) { throw "Select one bench mode per build." }
        $BenchBoost52VResume9 = $true
    }
    if ($BenchBoost52VMatched11) {
        if ($BenchBoost52VTrial10) { throw "Select one bench mode per build." }
        $BenchBoost52VTrial10 = $true
    }
    if ($BenchBoost52VTrial10) {
        if ($BenchBoost52VResume9) { throw "Select one bench mode per build." }
        $BenchBoost52VResume9 = $true
    }
    if ($BenchBoost52VResume9) {
        if ($BenchBoost52VWidth8 -or $BenchBoost52VEnergy7 -or $BenchBoost52VCan6) {
            throw "Select one bench mode per build."
        }
        $BenchBoost52VCan6 = $true
    }
    if ($BenchBoost52VWidth8) {
        if ($BenchBoost52VEnergy7 -or $BenchBoost52VCan6) { throw "Select one bench mode per build." }
        $BenchBoost52VCan6 = $true
    }
    if ($BenchBoost52VEnergy7) {
        if ($BenchBoost52VCan6) { throw "Select one bench mode per build." }
        $BenchBoost52VCan6 = $true
    }
    if ($BenchBoost52VCan6) {
        if ($BenchBoost52VTiming5) { throw "Select one bench mode per build." }
        $BenchBoost52VTiming5 = $true
    }
    if ($BenchBoost52VTiming5) {
        if ($BenchBoost52VCan4) { throw "Select one bench mode per build." }
        $BenchBoost52VCan4 = $true
    }
    if ($BenchBoost52VCan4) {
        if ($BenchBoost52VStep) { throw "Select one bench mode per build." }
        $BenchBoost52VStep = $true
    }
    if ($BenchBoost52V -or $BenchBoost52VStep) {
        if ($BenchBoost52V -and $BenchBoost52VStep) { throw "Select one bench mode per build." }
        if ($defines.Count) { throw "Select one bench mode per build." }
        $output = "build/mppt_rev2_boost_52v_light_can2"
        $defines = @("-DMPPT_BENCH_FIRST_TRANSFER", "-DMPPT_BENCH_LOW_VOLTAGE_REGULATION",
                     "-DMPPT_BENCH_BATTERY_OUTPUT", "-DMPPT_BENCH_BATTERY_OUTPUT_5V",
                     "-DMPPT_BENCH_BATTERY_OUTPUT_CONTINUOUS", "-DMPPT_BENCH_BATTERY_OUTPUT_10V",
                     "-DMPPT_BENCH_PROTECTION", "-DMPPT_BOOST_52V")
    }
    if ($BenchBoost52VStep) {
        $output = "build/mppt_rev2_boost_52v_step3"
        $defines += "-DMPPT_BOOST_STEP"
        if ($BenchBoost52VCan4) {
            $output = "build/mppt_rev2_boost_52v_can4"
            $defines += "-DMPPT_CAN4"
            if ($BenchBoost52VTiming5) {
                $output = "build/mppt_rev2_boost_52v_timing5"
                $defines += "-DMPPT_TIMING5"
                if ($BenchBoost52VCan6) {
                    $output = "build/mppt_rev2_boost_52v_can6"
                    $defines += "-DMPPT_CAN6"
                    if ($BenchBoost52VResume9) {
                        $output = "build/mppt_rev2_boost_52v_resume9"
                        $defines += "-DMPPT_RESUME9"
                        if ($BenchBoost52VLimit12) {
                            $output = "build/mppt_rev2_boost_52v_limit12"
                            $defines += "-DMPPT_LIMIT12"
                            if ($BenchBoost52VStandalone13) {
                                $output = "build/mppt_rev2_boost_52v_standalone13"
                                $defines += "-DMPPT_STANDALONE13"
                                if ($BenchBoost52VRestore15) {
                                    $output = "build/mppt_rev2_boost_52v_restore15"
                                    $defines += "-DMPPT_RESTORE15"
                                    if ($BenchBoost44VCv16) {
                                        $output = "build/mppt_rev2_boost_44v_cv16"
                                        $defines += "-DMPPT_CV16"
                                        if ($BenchBoost46VCv17) {
                                            $output = "build/mppt_rev2_boost_46v_cv17"
                                            $defines += "-DMPPT_CV17"
                                            if ($BenchBoost46VCv19) {
                                                $output = "build/mppt_rev2_boost_46v_cv19"
                                                $defines += "-DMPPT_CV19"
                                                if ($BenchBoost52VCv20) {
                                                    $output = "build/mppt_rev2_boost_52v_cv20"
                                                    $defines += "-DMPPT_CV20"
                                                    if ($BenchBoost52VCv22) {
                                                        $output = "build/mppt_rev2_boost_52v_cv22"
                                                        $defines += "-DMPPT_CV22"
                                                        if ($BenchBoost52VCal23) {
                                                            $output = "build/mppt_rev2_boost_52v_cal23"
                                                            $defines += "-DMPPT_CAL23"
                                                            if ($BenchBoost52VContinuous24) {
                                                                $output = "build/mppt_rev2_boost_52v_continuous24"
                                                                $defines += "-DMPPT_CONTINUOUS24"
                                                                if ($BenchBoost52VStable25) {
                                                                    $output = "build/mppt_rev2_boost_52v_stable25"
                                                                    $defines += "-DMPPT_STABLE25"
                                                                    if ($BenchBoost52VNoLoad26) {
                                                                        $output = "build/mppt_rev2_boost_52v_noload26"
                                                                        $defines += "-DMPPT_NOLOAD26"
                                                                        if ($BenchBoost52VLoad27) {
                                                                            $output = "build/mppt_rev2_boost_52v_load27"
                                                                            $defines += "-DMPPT_LOAD27"
                                                                            if ($BenchBoost52VLoad28) {
                                                                                $output = "build/mppt_rev2_boost_52v_load28"
                                                                                $defines += "-DMPPT_LOAD28"
                                                                                if ($BenchBoost52VFeedback29) {
                                                                                    $output = "build/mppt_rev2_boost_52v_feedback29"
                                                                                    $defines += "-DMPPT_FEEDBACK29"
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    if ($BenchBoost52VWidth21) {
                                                        $output = "build/mppt_rev2_boost_52v_width21"
                                                        $defines += "-DMPPT_WIDTH21"
                                                    }
                                                }
                                            }
                                            if ($BenchBoost46VCv18) {
                                                $output = "build/mppt_rev2_boost_46v_cv18"
                                                $defines += "-DMPPT_CV18"
                                            }
                                        }
                                    }
                                }
                                if ($BenchBoost52VStep14) {
                                    $output = "build/mppt_rev2_boost_52v_step14"
                                    $defines += "-DMPPT_STEP14"
                                }
                            }
                        }
                        if ($BenchBoost52VTrial10) {
                            $output = "build/mppt_rev2_boost_52v_trial10"
                            $defines += "-DMPPT_TRIAL10"
                            if ($BenchBoost52VMatched11) {
                                $output = "build/mppt_rev2_boost_52v_matched11"
                                $defines += "-DMPPT_MATCHED11"
                            }
                        }
                    }
                    if ($BenchBoost52VWidth8) {
                        $output = "build/mppt_rev2_boost_52v_width8"
                        $defines += "-DMPPT_WIDTH8"
                    }
                    if ($BenchBoost52VEnergy7) {
                        $output = "build/mppt_rev2_boost_52v_energy7"
                        $defines += "-DMPPT_ENERGY7"
                    }
                }
            }
        }
    }
    $sources = @("startup.c","main.c")
    if ($Bench39) {
        $output = "build/mppt_rev2_v39_auto_limits"
        if ($Bench40) {
            $output = "build/mppt_rev2_v40_voltage_pwm"
            $defines += "-DMPPT_BENCH40"
            if ($Bench41) {
                $output = "build/mppt_rev2_v41_adaptive_pwm"
                $defines += "-DMPPT_BENCH41"
                if ($Bench42) {
                    $output = "build/mppt_rev2_v42_continuous_cccv"
                    $defines += "-DMPPT_BENCH42"
                    if ($Bench43) {
                        $output = "build/mppt_rev2_v43_pwm_handoff"
                        $defines += "-DMPPT_BENCH43"
                        if ($Bench44) {
                            $output = "build/mppt_rev2_v44_cv52"
                            $defines += "-DMPPT_BENCH44"
                            if ($Bench45) {
                                $output = "build/mppt_rev2_v45_u4_guard"
                                $defines += "-DMPPT_BENCH45"
                                if ($Bench46) {
                                    $output = "build/mppt_rev2_v46_load_check"
                                    $defines += "-DMPPT_BENCH46"
                                    if ($Bench47) {
                                        $output = "build/mppt_rev2_v47_cv546_bench"
                                        $defines += "-DMPPT_BENCH47"
                                        if ($Bench48) {
                                            $output = "build/mppt_rev2_v48_pv_po"
                                            $defines += "-DMPPT_BENCH48"
                                            if ($Bench49) {
                                                $output = "build/mppt_rev2_v49_cv_priority"
                                                $defines += "-DMPPT_BENCH49"
                                                if ($Bench50) {
                                                    $output = "build/mppt_rev2_v50_cv_hold"
                                                    $defines += "-DMPPT_BENCH50"
                                                    if ($Bench51) {
                                                        $output = "build/mppt_rev2_v51_thermal_ab"
                                                        $defines += "-DMPPT_BENCH51"
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        $defines += @("-DMPPT_BENCH39","-DMPPT_BENCH38","-DMPPT_BENCH37","-DMPPT_BENCH36","-DMPPT_BENCH35","-DMPPT_BENCH34","-DMPPT_BENCH33")
    }
    if ($Bench38) {
        $output = "build/mppt_rev2_v38_load"
        $defines += @("-DMPPT_BENCH38","-DMPPT_BENCH37","-DMPPT_BENCH36","-DMPPT_BENCH35","-DMPPT_BENCH34","-DMPPT_BENCH33")
    }
    if ($Bench37) {
        $output = "build/mppt_rev2_v37_duty"
        $defines += @("-DMPPT_BENCH37","-DMPPT_BENCH36","-DMPPT_BENCH35","-DMPPT_BENCH34","-DMPPT_BENCH33")
    }
    if ($Bench36) {
        $output = "build/mppt_rev2_v36_voltage_packets"
        $defines += @("-DMPPT_BENCH36","-DMPPT_BENCH35","-DMPPT_BENCH34","-DMPPT_BENCH33")
    }
    if ($Bench35) {
        $output = "build/mppt_rev2_v35_packet_pwm"
        $defines += @("-DMPPT_BENCH35","-DMPPT_BENCH34","-DMPPT_BENCH33")
    }
    if ($Bench34) {
        $output = "build/mppt_rev2_v34_voltage_pwm"
        $defines += @("-DMPPT_BENCH34","-DMPPT_BENCH33")
    }
    if ($Bench33) {
        $output = "build/mppt_rev2_v33_24v_light_load"
        $defines += "-DMPPT_BENCH33"
    }
    if ($ChargerShadow30) {
        $output = "build/mppt_rev2_v30_shadow_gates_off"
        if ($Scope32) {
            $output = "build/mppt_rev2_v32_pa7_pb0_logic_only"
            $defines += @("-DMPPT_SCOPE32")
        }
        if ($Scope31) {
            $output = "build/mppt_rev2_v31_scope_only"
            $defines += @("-DMPPT_SCOPE31")
        }
        $defines += @("-DMPPT_SHADOW30","-DMPPT_STANDALONE13","-DMPPT_BENCH_CAN_TELEMETRY_ONLY")
        $sources += @("boost_control.c","charge_guard.c","charger30.c","shadow30.c")
    }
    $optimization = if ($BenchBoost46VCv18) { "-O2" } else { "-Os" }
    $controlBuilds = @("Bench52","Solar52","Bench53","Bench54","Solar54","Bench55","Bench56","Bench57","Solar57","Bench58","Bench59","Bench60","Bench61","Bench62","Replay63","Bench64","Bench65","Bench66","Bench67","Bench68","Bench69","Bench70")
    $selected = @($controlBuilds | Where-Object { $PSBoundParameters[$_] })
    if ($selected.Count) {
        if ($selected.Count -ne 1) { throw "Choose one firmware version" }
        foreach ($key in $PSBoundParameters.Keys) {
            if ($key -notin $controlBuilds -and $key -ne "Zig") { throw "Standalone control build required" }
        }
        $output = "build/mppt_rev2_v52_dc"
        $sources = @("startup.c","control/main.c","control/controller.c","control/mppt.c")
        $defines = @("-DMPPT_BENCH_PROTECTION","-DMPPT_BENCH42")
        if ($Replay63) {
            $sources = @("startup.c","control/replay63.c")
            $defines = @("-DMPPT_BENCH_PROTECTION")
            $output = "build/mppt_rev2_v63_scope_only"
        }
        if ($Bench70) {
            $defines += @("-DSOFT54","-DBENCH55","-DBENCH56","-DCONTROL57","-DBENCH58","-DBENCH60","-DBENCH61","-DBENCH62","-DBENCH64","-DBENCH65","-DBENCH66","-DBENCH67","-DBENCH68","-DBENCH70")
            $sources = @("startup.c","v69/main.c","control/direct66.c")
            $output = "build/mppt_rev2_v70_dc"
        } elseif ($Bench58 -or $Bench59 -or $Bench60 -or $Bench61 -or $Bench62 -or $Bench64 -or $Bench65 -or $Bench66 -or $Bench67 -or $Bench68 -or $Bench69) {
            $defines += @("-DSOFT54","-DBENCH55","-DBENCH56","-DCONTROL57","-DBENCH58")
            $output = "build/mppt_rev2_v58_dc"
            if ($Bench66 -or $Bench67 -or $Bench68 -or $Bench69) {
                $defines += @("-DBENCH60","-DBENCH61","-DBENCH62","-DBENCH64","-DBENCH65","-DBENCH66")
                $sources = @("startup.c","control/main.c","control/direct66.c")
                $output = "build/mppt_rev2_v66_dc"
                if ($Bench67 -or $Bench68 -or $Bench69) {
                    $defines += "-DBENCH67"
                    $output = "build/mppt_rev2_v67_dc"
                    if ($Bench68 -or $Bench69) {
                        $defines += "-DBENCH68"
                        $output = "build/mppt_rev2_v68_dc"
                        if ($Bench69) {
                            $sources = @("startup.c","v69/main.c","control/direct66.c")
                            $output = "build/mppt_rev2_v69_dc"
                        }
                    }
                }
            }
            if ($Bench65) {
                $defines += @("-DBENCH60","-DBENCH61","-DBENCH62","-DBENCH64","-DBENCH65")
                $output = "build/mppt_rev2_v65_dc"
            }
            if ($Bench64) {
                $defines += @("-DBENCH60","-DBENCH61","-DBENCH62","-DBENCH64")
                $output = "build/mppt_rev2_v64_dc"
            }
            if ($Bench62) {
                $defines += @("-DBENCH60","-DBENCH61","-DBENCH62")
                $output = "build/mppt_rev2_v62_dc"
            }
            if ($Bench61) {
                $defines += @("-DBENCH60","-DBENCH61")
                $output = "build/mppt_rev2_v61_dc"
            }
            if ($Bench60) {
                $defines += "-DBENCH60"
                $output = "build/mppt_rev2_v60_dc"
            }
            if ($Bench59) {
                $defines += "-DBENCH59"
                $output = "build/mppt_rev2_v59_dc"
            }
        }
        if ($Bench57 -or $Solar57) {
            $defines += @("-DSOFT54","-DBENCH55","-DBENCH56","-DCONTROL57")
            $output = "build/mppt_rev2_v57_dc"
            if ($Solar57) {
                $defines += "-DSOLAR52"
                $output = "build/mppt_rev2_v57_solar"
            }
        }
        if ($Bench56) {
            $defines += @("-DSOFT54","-DBENCH55","-DBENCH56")
            $output = "build/mppt_rev2_v56_dc"
        }
        if ($Bench55) {
            $defines += @("-DSOFT54","-DBENCH55")
            $output = "build/mppt_rev2_v55_dc"
        }
        if ($Bench54 -or $Solar54) {
            $defines += "-DSOFT54"
            $output = "build/mppt_rev2_v54_dc"
            if ($Solar54) {
                $defines += "-DSOLAR52"
                $output = "build/mppt_rev2_v54_solar"
            }
        }
        if ($Bench53) {
            $defines += "-DBENCH53"
            $output = "build/mppt_rev2_v53_dc"
        }
        if ($Solar52) {
            $defines += "-DSOLAR52"
            $output = "build/mppt_rev2_v52_solar"
        }
        $optimization = "-O2"
    }
    & $Zig cc @defines -target thumb-freestanding-eabi -mcpu=cortex_m3 -mthumb `
        -std=gnu11 $optimization -Wall -Wextra -Werror -ffreestanding -fno-builtin `
        -fno-unwind-tables -fno-asynchronous-unwind-tables `
        -ffunction-sections -fdata-sections -nostdlib `
        "-Wl,-T,stm32f103rc.ld" "-Wl,-e,reset_handler" "-Wl,--gc-sections" `
        @sources -o "$output.elf"
    if ($LASTEXITCODE -ne 0) { throw "Firmware link failed ($LASTEXITCODE)." }

    & $Zig objcopy -O binary "$output.elf" "$output.bin"
    if ($LASTEXITCODE -ne 0) { throw "Binary conversion failed ($LASTEXITCODE)." }

    # Intel HEX with explicit flash addresses for the UART bootloader tool.
    $flashBase = 0x08000000
    $binary = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot "$output.bin"))
    $hex = [Collections.Generic.List[string]]::new()
    for ($offset = 0; $offset -lt $binary.Length; $offset += 16) {
        $address = $flashBase + $offset
        if (($address -band 0xffff) -eq 0) {
            $upper = $address -shr 16
            $checksum = (-2 - 4 - ($upper -shr 8) - ($upper -band 255)) -band 255
            $hex.Add((":02000004{0:X4}{1:X2}" -f $upper, $checksum))
        }
        $count = [Math]::Min(16, $binary.Length - $offset)
        $low = $address -band 0xffff
        $sum = $count + ($low -shr 8) + ($low -band 255)
        for ($i = 0; $i -lt $count; $i++) {
            $sum += $binary[$offset + $i]
        }
        $data = [BitConverter]::ToString($binary, $offset, $count).Replace("-", "")
        $hex.Add((":{0:X2}{1:X4}00{2}{3:X2}" -f $count, $low, $data, ((-$sum) -band 255)))
    }
    $hex.Add(":00000001FF")
    [IO.File]::WriteAllLines((Join-Path $PSScriptRoot "$output.hex"), $hex)

    Write-Output "Build succeeded."
    foreach ($artifact in @("$output.elf", "$output.bin", "$output.hex")) {
        $file = Get-Item -LiteralPath $artifact
        Write-Output ("  {0} ({1} bytes)" -f $file.FullName, $file.Length)
    }
}
finally {
    Pop-Location
}
