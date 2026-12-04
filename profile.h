/* Copyright (C) Steve Rabin, 2000.
 * All rights reserved worldwide.
 *
 * This software is provided "as is" without express or implied
 * warranties. You may freely copy and compile this source into
 * applications you distribute provided that the copyright text
 * below is included in the resulting source code, for example:
 * "Portions Copyright (C) Steve Rabin, 2000"
 */

#ifndef _PROFILE_H //TODO: 
#define _PROFILE_H
#include <string>

void Init(void); //TODO: naming, dont need to have profile everywhere
void ProfileBegin(const std::string& name); //TODO: dont use raw pointer for output, string_view
void ProfileEnd(const std::string& name);
void DrawOutput(void);
void StoreInHistory(const std::string& name, float percent);
void GetFromHistory(const std::string& name, float* ave, float* min, float* max);
//void Draw(void); //TODO: set the function private, move to cpp file

#endif
