#pragma once
// Stand-in for the update library, only what we ask it. The tests set these
static struct { bool on = false; size_t got = 0, all = 0; bool isRunning() { return on; } size_t progress() { return got; } size_t size() { return all; } } Update;
