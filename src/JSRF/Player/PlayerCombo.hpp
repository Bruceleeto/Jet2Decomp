/* JSRF Decompilation: JSRF/Player/PlayerCombo.hpp
Declarations for the CPlayer methods 0x0009B4D0-0x0009C3B1: the throw of an
item, the combo counter with the ProfK clips it triggers, and the score
popups of the tricks.

*/

#ifndef PLAYERCOMBO_HPP
#define PLAYERCOMBO_HPP

#include "PlayerMethodsTwo.hpp"
#include "PlayerMovement.hpp" // SetWindowValues_MAYBE

// Plays a ProfK commentary clip (cdecl)
void playProfKClip(UINT clipID, UINT charID_MAYBE, UINT secondRow);

// Whether bit `mask` of ProfK mode byte `byteIndex` is set (cdecl: the callers pop
// the arguments)
BOOL testProfKMode(UINT byteIndex, UINT mask);

// Score multipliers of the combo: one row per combo count (the combo is
// capped at 8), column 0 for most tricks, column 1 when the last trick is 3
extern int comboMultipliers[9][2];

// Table indexed by the values of the table at CPlayer::popupTable, which
// ShowPopup and ShowAnimationPopup pass to SetWindowValues_MAYBE
extern UINT g_popupTextIds_MAYBE[98];

#endif
