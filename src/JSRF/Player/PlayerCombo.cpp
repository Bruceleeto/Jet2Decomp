/* JSRF Decompilation: JSRF/Player/PlayerCombo.cpp
CPlayer methods 0x0009B4D0-0x0009C3B1: the throw of an item (ThrowBomb,
PlaceMine), the combo counter, the ProfK clips the player triggers, and the
score popups of the tricks.
*/

#include "PlayerCombo.hpp"
#include "PlayerStateTables.hpp" // PlayerStateEntry
#include "../../MUSASHI/MMath.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// Address: 0x0009B4D0
// Status: matching
void CPlayer::UpdateClearOverlay() {
	this->ClearOverlayState();
}

// Starts the throw of an item (a spray-can attack, say) at the target of the
// lock-on, or ahead of the player without one. isBall picks the slot
// (projectileType for a bomb, else ballMode); targetId is the target's id, or -1 for the
// one lockOnPointId names. Returns 0 while a throw is in progress.
// The direction (0-7) is the angle to the target cut into eight sectors; the
// two tables are mirrored by whether IsMirrored holds. On skates (movement
// state 0 or 1, and not IsMirrored) the throw is an attack stance
// (animationLocked = 1, animation 0xB0 + direction); otherwise an animation
// 0x102 + direction is started through EntryAnimationFrames.
// The original keeps -1 (edi) and 6 (ebp) in registers from the top and zero
// (ebx) only for the last part. That needs the store of 6 to throwTimer written
// in every case of the stance switch (VC7 merges them back into one store
// after it): the extra uses of 6 win it a register over 0. The stack slots
// (target at esp+0x10, scratch vector at esp+0x1C) match only with the two
// vectors in one array. The last mirrored step is a ternary of 7 and 5 (setg;
// lea [eax+eax+5]; mov), not arithmetic on the comparison.
// Address: 0x0009B4E0
// Status: matching
int CPlayer::ThrowBomb(int isBall, int targetId) {
	if (this->throwPending != 0) {
		return 0;
	}
	this->throwsBall = isBall;
	D3DVECTOR vectors[2]; // [0] the target, [1] a scratch vector
	int direction;
	if (this->lockOnPointId == -1 && targetId == -1) {
		if (isBall == 0) {
			this->projectileType = 2;
		} else {
			this->ballMode = 1;
		}
		this->projectileTarget = -1;
		this->ballTarget = -1;
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateX(this->angleX);
		RotateZ(this->angleZ);
		RotateY(this->angleY);
		vectors[1].x = 0.0f;
		vectors[1].y = 0.0f;
		vectors[1].z = 100.0f;
		TransformVertex(&vectors[0].x, &vectors[1].x);
		PopMatrix();
		direction = this->IsMirrored() != 0 ? 7 : 0;
	} else {
		if (isBall == 0) {
			this->projectileType = 1;
		} else {
			this->ballMode = 0;
		}
		this->projectileTarget = targetId;
		RegisteredPoint * point = g_pointRegistry.FindPoint(this->lockOnPointId);
		if (point != NULL) {
			this->projectileTarget = point->owner;
		}
		CPlayer * other = (CPlayer *)g_lpActMan->GetAction((eACTID)this->projectileTarget);
		if (other != NULL) {
			this->ballTarget = other->controllerIndex;
			vectors[0] = other->position;
		} else {
			this->ballTarget = -1;
		}
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateX(this->angleX);
		RotateZ(this->angleZ);
		RotateY(this->angleY);
		InverseMatrix();
		TransformVertex(&vectors[1].x, &vectors[0].x);
		PopMatrix();
		int angle = ATan(vectors[1].x, vectors[1].z);
		if (this->IsMirrored() != 0) {
			if (ABS(angle) <= 0x1555) {
				direction = 7;
			} else if (ABS(angle) >= 0x6AAA) {
				direction = 0;
			} else if (angle >= 0x5555) {
				direction = 2;
			} else if (angle >= 0x2AAA) {
				direction = 4;
			} else if (angle >= 0x1555) {
				direction = 6;
			} else if (angle <= -0x6AAA) {
				direction = 1;
			} else if (angle <= -0x2AAA) {
				direction = 3;
			} else {
				direction = angle > -0xE38 ? 7 : 5;
			}
		} else {
			if (ABS(angle) <= 0x1555) {
				direction = 0;
			} else if (ABS(angle) >= 0x6AAA) {
				direction = 7;
			} else if (angle >= 0x5555) {
				direction = 6;
			} else if (angle >= 0x2AAA) {
				direction = 4;
			} else if (angle >= 0x1555) {
				direction = 2;
			} else if (angle <= -0x6AAA) {
				direction = 5;
			} else if (angle <= -0x2AAA) {
				direction = 3;
			} else {
				direction = angle <= -0xE38;
			}
		}
	}
	vectors[1].x = vectors[0].x - this->position.x;
	vectors[1].z = vectors[0].z - this->position.z;
	int facing = ATan(vectors[1].x, vectors[1].z);
	PushIdentityMatrix();
	RotateY(facing);
	vectors[1].x = 0.0f;
	vectors[1].y = 0.5f;
	vectors[1].z = 0.866f;
	TransformVertex(&this->throwDirection.x, &vectors[1].x);
	PopMatrix();
	if (this->IsMirrored() == 0 && (this->movementState == MOVESTATE_SKATE || this->movementState == MOVESTATE_UNDEF)) {
		this->throwWaitsForAnimation = 1;
		switch (direction) {
		case 1:
			this->throwAnimation = 0xB1;
			this->throwTimer = 6;
			break;
		case 2:
			this->throwAnimation = 0xB2;
			this->throwTimer = 6;
			break;
		case 3:
			this->throwAnimation = 0xB3;
			this->throwTimer = 6;
			break;
		case 4:
			this->throwAnimation = 0xB4;
			this->throwTimer = 6;
			break;
		case 5:
			this->throwAnimation = 0xB5;
			this->throwTimer = 6;
			break;
		case 6:
			this->throwAnimation = 0xB6;
			this->throwTimer = 6;
			break;
		case 7:
			this->throwAnimation = 0xB7;
			this->throwTimer = 6;
			break;
		default:
			this->throwAnimation = 0xB0;
			this->throwTimer = 6;
		}
		this->requestedAnimation = this->throwAnimation;
		this->currentAnimation = 0;
		this->animationLocked = 1;
	} else {
		this->throwWaitsForAnimation = 0;
		int clip;
		switch (direction) {
		case 1:
			clip = 0x103;
			break;
		case 2:
			clip = 0x104;
			break;
		case 3:
			clip = 0x105;
			break;
		case 4:
			clip = 0x106;
			break;
		case 5:
			clip = 0x107;
			break;
		case 6:
			clip = 0x108;
			break;
		case 7:
			clip = 0x109;
			break;
		default:
			clip = 0x102;
		}
		this->throwTimer = 6;
		this->actionAnimation = clip;
		this->actionFramesLeft = (int)this->EntryAnimationFrames(clip);
		this->actionFrame = 0.0f;
		this->actionWeight = 0.0f;
	}
	this->throwPending = 1;
	this->throwCooldown = 0x1E;
	return 1;
}

// Starts the throw of an item (see ThrowBomb for the version that aims at
// a target): the player throws it ahead. The direction code is 7 when
// IsMirrored holds, else 0; the original compares it with 1, so the
// result is always 0x102.
// The store of 6 to throwTimer is written in both cases of the switch, as in
// ThrowBomb: VC7 merges it into one store scheduled after pop ebx; written
// once before or after the switch it lands before the pop.
// Address: 0x0009B9B0
// Status: matching
int CPlayer::PlaceMine() {
	if (this->throwPending != 0) {
		return 0;
	}
	this->throwsBall = 0;
	this->projectileType = 0;
	this->projectileTarget = -1;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	RotateX(this->angleX);
	RotateZ(this->angleZ);
	RotateY(this->angleY);
	D3DVECTOR offset;
	D3DVECTOR ahead;
	offset.x = 0.0f;
	offset.y = 0.0f;
	offset.z = -100.0f;
	TransformVertex(&ahead.x, &offset.x);
	PopMatrix();
	int direction = this->IsMirrored() != 0 ? 7 : 0;
	offset.x = ahead.x - this->position.x;
	offset.z = ahead.z - this->position.z;
	int angle = ATan(offset.x, offset.z);
	PushIdentityMatrix();
	RotateY(angle);
	offset.x = 0.0f;
	offset.y = 0.0f;
	offset.z = 1.0f;
	TransformVertex(&this->throwDirection.x, &offset.x);
	PopMatrix();
	this->throwWaitsForAnimation = 0;
	int clip;
	switch (direction) {
	case 1:
		clip = 0x103;
		this->throwTimer = 6;
		break;
	default:
		clip = 0x102;
		this->throwTimer = 6;
	}
	this->actionAnimation = clip;
	this->actionFramesLeft = (int)this->EntryAnimationFrames(clip);
	this->actionFrame = 0.0f;
	this->actionWeight = 0.0f;
	this->throwPending = 1;
	return 1;
}

// Address: 0x0009BB10
// Status: matching
void CPlayer::resetCombo_MAYBE() {
	this->comboLevel = 0;
	this->trickType_MAYBE = 0;
	this->comboScore = 0;
}

// Address: 0x0009BB30
// Status: matching
void CPlayer::ResetComboCount() {
	this->comboCount = 0;
}

// Plays the ProfK clips at certain combo lengths: "Sweet" (30), "Crazy"
// (50), "Tight" (100) and "Crazy" again (200).
// Address: 0x0009BB40
// Status: matching
void CPlayer::incrementCombo() {
	this->comboCount++;
	if (testProfKMode(1, 1) && this->controllerIndex == 0) {
		switch (this->comboCount) {
		case 30:
			playProfKClip(0x19, this->charID, 0);
			break;
		case 50:
			playProfKClip(0x1A, this->charID, 0);
			break;
		case 100:
			playProfKClip(0x1B, this->charID, 0);
			break;
		case 200:
			playProfKClip(0x1C, this->charID, 0);
			break;
		}
	}
}

// Address: 0x0009BCA0
// Status: matching
void CPlayer::IncrementGrindCombo() {
	this->grindComboCount++;
	if (testProfKMode(1, 2) && this->controllerIndex == 0 && this->grindComboCount == 20) {
		playProfKClip(0x1D, this->charID, 0);
	}
}

// Address: 0x0009BCF0
// Status: matching
void CPlayer::PlayProfKGoodJob() {
	if (testProfKMode(1, 4) && this->controllerIndex == 0) {
		playProfKClip(0x1E, this->charID, 0);
	}
}

// Address: 0x0009BD30
// Status: matching
void CPlayer::PlayProfKLongIdle() {
	if (this->idleTimer == 0x4B0 && this->controllerIndex == 0) {
		if (testProfKMode(1, 8)) {
			if (this->playerRNG(100) < 50) {
				playProfKClip(0x2F, this->charID, 0);
			} else {
				playProfKClip(0x30, this->charID, 0);
			}
		}
	}
}

// Address: 0x0009BD90
// Status: matching
void CPlayer::PlayProfKLowStaminaClip() {
	if (this->controllerIndex == 0) {
		if (testProfKMode(1, 0x10)) {
			if (this->playerRNG(100) < 50) {
				playProfKClip(0x43, this->charID, 0);
			} else {
				playProfKClip(0x44, this->charID, 0);
			}
		}
	}
}

// Address: 0x0009BDF0
// Status: matching
void CPlayer::PlayProfKDamageClip() {
	if (this->controllerIndex == 0) {
		if (testProfKMode(1, 0x20)) {
			if (this->playerRNG(100) < 50) {
				playProfKClip(0x45, this->charID, 0);
			} else {
				playProfKClip(0x46, this->charID, 0);
			}
		}
	}
}

// Both branches play the same clip (0x47): the original draws a random
// number and ignores it.
// Address: 0x0009BE50
// Status: matching
void CPlayer::PlayProfKDrown() {
	if (this->controllerIndex == 0) {
		if (testProfKMode(1, 0x40)) {
			if (this->playerRNG(100) < 50) {
				playProfKClip(0x47, this->charID, 0);
			} else {
				playProfKClip(0x47, this->charID, 0);
			}
		}
	}
}

// Address: 0x0009BEB0
// Status: matching
void CPlayer::PlayProfKPit() {
	if (this->controllerIndex == 0) {
		if (testProfKMode(1, 0x80)) {
			if (this->playerRNG(100) < 50) {
				playProfKClip(0x48, this->charID, 0);
			} else {
				playProfKClip(0x49, this->charID, 0);
			}
		}
	}
}

// Both branches play the same clip (0x42), as in PlayProfKDrown.
// Address: 0x0009BF10
// Status: matching
void CPlayer::PlayProfKGotGraffitiSoul() {
	if (this->controllerIndex == 0) {
		BOOL profKEnabled = testProfKMode(1, 0x100);
		if (profKEnabled) {
			if (this->playerRNG(100) < 50) {
				playProfKClip(0x42, this->charID, 0);
			} else {
				playProfKClip(0x42, this->charID, 0);
			}
		}
	}
}

// Shows the popup (type 0) for the table entry of the animation.
// The value is read in each arm of the if, the table at popupTable written out
// in each (no table local): VC7 then loads the flag before the table, pushes
// edi before the branch and merges the two g_popupTextIds_MAYBE loads after it. A
// table local, a ternary or an index local give other registers.
// Address: 0x0009BF70
// Status: matching
void CPlayer::ShowPopup(int animation, int position_MAYBE) {
	int row = this->GetStateEntry(animation)->popupRow;
	if (row != -1) {
		UINT value;
		if (this->mirrored != 0) {
			value = g_popupTextIds_MAYBE[((UINT (*)[2])this->popupTable)[row][1]];
		} else {
			value = g_popupTextIds_MAYBE[((UINT (*)[2])this->popupTable)[row][0]];
		}
		PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 0, value, position_MAYBE, 0);
		}
	}
}

// Address: 0x0009BFE0
// Status: matching
void CPlayer::IncrementGrindScore(UINT trickType_MAYBE) {
	if (trickType_MAYBE == this->trickType_MAYBE) {
		this->comboLevel++;
	} else {
		if (this->trickType_MAYBE == 1) {
			this->comboLevel++;
		}
		this->trickType_MAYBE = trickType_MAYBE;
	}
	if (this->comboLevel > 8) {
		this->comboLevel = 8;
	}
	int trickScore = (this->hasPointRailBonus ? 0x1EA : 0) + 10;
	int multiplier;
	if (this->trickType_MAYBE == 3) {
		multiplier = comboMultipliers[this->comboLevel][1];
	} else {
		multiplier = comboMultipliers[this->comboLevel][0];
	}
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (cam != NULL) {
		SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 2, trickScore, multiplier, this->comboScore);
	}
	this->score += multiplier * trickScore;
	this->comboScore += multiplier * trickScore;
	this->incrementCombo();
}

// ShowPopup with -1 as the popup's fourth argument (same spelling).
// Address: 0x0009C0C0
// Status: matching
void CPlayer::ShowAnimationPopup(int animation) {
	int row = this->GetStateEntry(animation)->popupRow;
	if (row != -1) {
		UINT value;
		if (this->mirrored != 0) {
			value = g_popupTextIds_MAYBE[((UINT (*)[2])this->popupTable)[row][1]];
		} else {
			value = g_popupTextIds_MAYBE[((UINT (*)[2])this->popupTable)[row][0]];
		}
		PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 0, value, -1, 0);
		}
	}
}

// Address: 0x0009C130
// Status: matching
void CPlayer::airScore(int trickType) {
	if (trickType != 1) {
		if (trickType == this->trickType_MAYBE || this->trickType_MAYBE == 1) {
			this->comboLevel++;
		}
		this->trickType_MAYBE = trickType;
	}
	if (this->comboLevel > 8) {
		this->comboLevel = 8;
	}
	int trickScore = (this->hasPointRailBonus ? 0x3D4 : 0) + 0x14;
	int multiplier;
	if (this->trickType_MAYBE == 3) {
		multiplier = comboMultipliers[this->comboLevel][1];
	} else {
		multiplier = comboMultipliers[this->comboLevel][0];
	}
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (cam != NULL) {
		SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 2, trickScore, multiplier, this->comboScore);
	}
	this->score += multiplier * trickScore;
	this->comboScore += multiplier * trickScore;
	this->incrementCombo();
}

// Address: 0x0009C210
// Status: matching
void CPlayer::ShowWallridePopup() {
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (cam != NULL) {
		SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 0, 2, 3, 0);
	}
}

// Address: 0x0009C240
// Status: matching
void CPlayer::wallrideHandlplantScore() {
	if (this->comboLevel > 8) {
		this->comboLevel = 8;
	}
	int trickScore = (this->hasPointRailBonus ? 0x5BE : 0) + 0x1E;
	int multiplier;
	if (this->trickType_MAYBE == 3) {
		multiplier = comboMultipliers[this->comboLevel][1];
	} else {
		multiplier = comboMultipliers[this->comboLevel][0];
	}
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (cam != NULL) {
		SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 2, trickScore, multiplier, this->comboScore);
	}
	this->score += multiplier * trickScore;
	this->comboScore += multiplier * trickScore;
	this->incrementCombo();
}

// Address: 0x0009C2F0
// Status: matching
void CPlayer::ShowFlagPopup() {
	PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
	if (cam != NULL) {
		if (((int (*)[2])this->popupTable)[0x3F][0] != 0) {
			SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 0, 1, 3, 0);
		} else {
			SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 0, 0, 3, 0);
		}
	}
}

// Address: 0x0009C350
// Status: matching
void CPlayer::EndCombo() {
	if (this->comboCount > 0) {
		PlayerCamera * cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			SetWindowValues_MAYBE(cam->textOverlayID_MAYBE, 1, this->comboCount, 0, 0);
		}
	}
	this->comboLevel = 0;
	this->trickType_MAYBE = 0;
	this->comboScore = 0;
	this->comboCount = 0;
	this->hasPointRailBonus = 0;
}

// Address: 0x0020E6F8
int comboMultipliers[9][2] = { { 1, 1 }, { 2, 2 }, { 4, 4 }, { 8, 8 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 } };

// Address: 0x0020E738
DWORD g_cappedComboMultipliers_MAYBE[2] = {
	8, 0x10
};


