#ifndef INS_TUTORIAL_SHARED_H
#define INS_TUTORIAL_SHARED_H

#define INS_TUTORIAL_WEAPON_CLASS   "ins_tutorial_rifle"
#define INS_TUTORIAL_VIEWMODEL      "models/weapons/v_m4a1.mdl"
#define INS_TUTORIAL_WORLDMODEL     "models/weapons/w_m4a1.mdl"
#define INS_TUTORIAL_TARGET_MODEL   "models/physics_props/trafficdelineator.mdl"
#define INS_TUTORIAL_TARGET_CLASS   "ins_tutorial_target"

#define INS_TUTORIAL_TARGET_COUNT   3
#define INS_TUTORIAL_MOVE_DIST      180.0f
#define INS_TUTORIAL_TURN_ANGLE     0.40f
#define INS_TUTORIAL_FALLBACK_ORIGIN 1426.51f, 5869.92f, 21.7363f
#define INS_TUTORIAL_FALLBACK_ANGLES 0.0f, 105.0f, 0.0f

enum InsTutorialStep_t
{
    INS_TUT_STEP_MOVE = 0,
    INS_TUT_STEP_LOOK,
    INS_TUT_STEP_SHOOT,
    INS_TUT_STEP_DONE,
    INS_TUT_STEP_COUNT
};

#endif
