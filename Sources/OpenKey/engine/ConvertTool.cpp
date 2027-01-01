//
//  ConvertTool.cpp
//  OpenKey
//
//  Created by Tuyen on 9/4/19.
//  Copyright © 2019 Tuyen Mai. All rights reserved.
//
#include <locale>
#include <codecvt>
#include "ConvertTool.h"
#include "Engine.h"
#include <iostream>
#include <memory.h>

//option
bool convertToolDontAlertWhenCompleted = false;
bool convertToolToAllCaps = false;
bool convertToolToAllNonCaps = false;
bool convertToolToCapsFirstLetter = false;
bool convertToolToCapsEachWord = false;
bool convertToolRemoveMark = false;
Uint8 convertToolFromCode = 0;
Uint8 convertToolToCode = 0;
int convertToolHotKey = 0;

static vector<Uint8> _breakCode = {'.', '?', '!'};

static bool findKeyCode(const Uint32& charCode, const Uint8& code, int& j, int& k) {
    //find character which has tone/mark
    for (map<Uint32, vector<Uint16>>::iterator it = _codeTable[code].begin(); it != _codeTable[code].end(); ++it) {
        for (int z = 0; z < it->second.size(); z++) {
            if (charCode == it->second[z]) {
                j = it->first;
                k = z;
                return true;
            }//end if
        }
    }
    return false;
}

static Uint16 getUnicodeCompoundMarkIndex(const Uint16& mark) {
    for (int i = 0; i < 5; i++) {
        if (mark == _unicodeCompoundMark[i]) {
            return ((i + 1) << 13);
        }
    }
    return 0;
}

// Appends a code-table value to the output. Legacy two-character tables (VNI,
// CP 1258, BK HCM 2, Vietware X) pack the two bytes as low word / high word.
static void appendTarget(vector<wchar_t>& out, Uint16 target, int code) {
    if (code == 3) { //Unicode Compound
        if ((target >> 13) > 0) {
            out.push_back((wchar_t)(target & 0x1FFF));
            out.push_back((wchar_t)_unicodeCompoundMark[(target >> 13) - 1]);
        } else {
            out.push_back((wchar_t)target);
        }
    } else if (IS_LEGACY_DOUBLE_CODE(code)) {
        if (HIBYTE(target) > 32) {
            out.push_back((wchar_t)(Uint8)target);
            out.push_back((wchar_t)(target >> 8));
        } else {
            out.push_back((wchar_t)(Uint8)target);
        }
    } else {
        out.push_back((wchar_t)target);
    }
}

string convertUtil(const string& sourceString) {
    wstring data = utf8ToWideString(sourceString);
    Uint16 t = 0, target;
    int j, k, p;
    vector<wchar_t> _temp;
    bool hasBreak = false;
    bool shouldUpperCase = false;
    if (convertToolToCapsFirstLetter || convertToolToCapsEachWord)
        shouldUpperCase = true;
    if (convertToolToAllNonCaps)
        shouldUpperCase = false;
    
    for (int i = 0; i < data.size(); i++) {
        p = 0;
        //find char with tone/mark
        if (i < data.size() - 1) {
            switch (convertToolFromCode) {
                case 2: //VNI
                case 4: //1258
                case 8: //BK HCM 2
                case 9: //Vietware X
                    t = (Uint16)data[i] | (data[i+1] << 8);
                    p = 1;
                    break;
                case 3:{ //Unicode Compound
                    target = getUnicodeCompoundMarkIndex(data[i+1]);
                    if (target > 0){
                        t = (Uint16)data[i] | target;
                        p = 1;
                    } else {
                        t = (Uint16)data[i];
                    }
                    break;
                }
                default:
                    t = (Uint16)data[i];
                    break;
            }
            
            if (findKeyCode(t, convertToolFromCode, j, k)) {
                i += p;
                target = _codeTable[convertToolToCode][j][k];
                if ((convertToolToAllCaps || shouldUpperCase) && k % 2 != 0) {
                    target = _codeTable[convertToolToCode][j][k-1];
                } else if ((convertToolToAllNonCaps || !shouldUpperCase) && k % 2 == 0) {
                    target = _codeTable[convertToolToCode][j][k+1];
                }
                
                //remove mark/tone
                if (convertToolRemoveMark) {
                    target = keyCodeToCharacter((Uint8)j);
                    if (convertToolToAllCaps) {
                        target = towupper(target);
                    } else if (convertToolToAllNonCaps) {
                        target = towlower(target);
                    }
                }
                
                appendTarget(_temp, target, convertToolToCode);
                shouldUpperCase = false;
                hasBreak = false;
                continue;
            }
        }
        
        //find primary keycode first
        t = (Uint16)data[i];
        if (findKeyCode(t, convertToolFromCode, j, k)) {
            target = _codeTable[convertToolToCode][j][k];
            if ((convertToolToAllCaps || shouldUpperCase) && k % 2 != 0) {
                target = _codeTable[convertToolToCode][j][k-1];
            } else if ((convertToolToAllNonCaps || !shouldUpperCase) && k % 2 == 0) {
                target = _codeTable[convertToolToCode][j][k+1];
            }
            
            //remove mark/tone
            if (convertToolRemoveMark) {
                target = keyCodeToCharacter((Uint8)j);
                if (convertToolToAllCaps) {
                    target = towupper(target);
                } else if (convertToolToAllNonCaps){
                    target = towlower(target);
                }
            }
            
            appendTarget(_temp, target, convertToolToCode);
            shouldUpperCase = false;
            hasBreak = false;
            continue;
        }
        
        //if dont find => normal char
        if (convertToolToAllCaps || shouldUpperCase)
            _temp.push_back(towupper(data[i]));
        else if (convertToolToAllNonCaps || !shouldUpperCase)
            _temp.push_back(towlower(data[i]));
        else
            _temp.push_back(data[i]);
        
        if (t == '\n' || (hasBreak && t == ' ')) {
            if (convertToolToCapsFirstLetter || convertToolToCapsEachWord)
                shouldUpperCase = true;
        } else if (t == ' ' && convertToolToCapsEachWord) {
            shouldUpperCase = true;
        } else if (std::find(_breakCode.begin(), _breakCode.end(), t) != _breakCode.end()) {
            hasBreak = true;
        } else {
            shouldUpperCase = false;
            hasBreak = false;
        }
    }
    _temp.push_back(0);
    wstring str(_temp.begin(), _temp.end());
    return wideStringToUtf8(str);
}

