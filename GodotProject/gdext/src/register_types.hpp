#pragma once

#ifdef DHARANI_BUILD_GDEXT
#include <godot_cpp/core/class_db.hpp>

void initialize_dharani_module(godot::ModuleInitializationLevel p_level);
void uninitialize_dharani_module(godot::ModuleInitializationLevel p_level);
#endif
