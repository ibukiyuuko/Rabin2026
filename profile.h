/* Copyright (C) Steve Rabin, 2000.
 * All rights reserved worldwide.
 *
 * This software is provided "as is" without express or implied
 * warranties. You may freely copy and compile this source into
 * applications you distribute provided that the copyright text
 * below is included in the resulting source code, for example:
 * "Portions Copyright (C) Steve Rabin, 2000"
 */

#pragma once
#include <string>

void Init(void);
void ProfileBegin(const std::string& name);
void ProfileEnd(const std::string& name);
void DrawOutput(void);
