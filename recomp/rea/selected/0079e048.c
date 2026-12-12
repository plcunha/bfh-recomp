// 0079e048 FUN_0079e048 [[0079e048, 0079e133]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_0079e048(float *param_1,char param_2,float param_3,float param_4)

{
  float fVar1;
  float fVar2;
  float10 fVar3;
  char cStack00000007;
  undefined4 uVar4;
  
  uVar4 = 0x49;
  if ((*param_1 <= _DAT_00d2b098) || (cStack00000007 = '\0', param_2 != '\0')) {
    cStack00000007 = '\x01';
  }
  if (*(char *)((int)param_1 + 0x1e) != '\0') {
    fVar3 = (float10)FUN_004873c3(param_1[6] - ((param_1[5] * param_4) / *param_1) * param_1[3],0);
    param_1[6] = (float)fVar3;
    if ((*(char *)(param_1 + 7) == '\0') || ((float)fVar3 <= 0.0)) {
      *(undefined1 *)((int)param_1 + 0x1e) = 0;
    }
    if (cStack00000007 != '\0') {
      *(undefined1 *)((int)param_1 + 0x1e) = 0;
    }
    if (*(char *)((int)param_1 + 0x1e) == '\0') {
      uVar4 = 0x2b;
    }
    goto LAB_0079e128;
  }
  if (param_1[1] <= 0.0) {
    fVar3 = (float10)1;
LAB_0079e0b3:
    param_1[6] = (float)fVar3;
  }
  else if (param_3 <= 0.0) {
    fVar3 = (float10)FUN_0050104d((param_4 / param_1[1]) * param_1[4] + param_1[6],0x3f800000);
    goto LAB_0079e0b3;
  }
  if (*(char *)(param_1 + 7) != '\0') {
    fVar1 = param_1[6];
    fVar2 = param_1[2];
    if (((!NAN(fVar2) && !NAN(fVar1)) && fVar2 < fVar1 != (fVar2 == fVar1)) &&
       (cStack00000007 == '\0')) {
      *(undefined1 *)((int)param_1 + 0x1e) = 1;
      uVar4 = 0x2a;
    }
  }
LAB_0079e128:
  *(undefined1 *)(param_1 + 7) = 0;
  return uVar4;
}


