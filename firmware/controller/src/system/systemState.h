#pragma once

/* Enum class representing the different states of the AstroTrack system */
enum class SystemState
{
    Initializing,
    Calibrating,
    Idle,
    Searching,
    Locked,
    Lost, 
    Error
};