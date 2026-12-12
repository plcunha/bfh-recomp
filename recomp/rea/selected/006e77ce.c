// 006e77ce FUN_006e77ce [[006e77ce, 006e78fb]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __thiscall FUN_006e77ce(int param_1)

{
  float *pfVar1;
  float fVar2;
  int iVar3;
  float10 fVar4;
  float in_stack_00000010;
  undefined1 auStack_10 [12];
  
  if ((in_stack_00000010 <= 0.0) ||
     (pfVar1 = (float *)(*(int *)(param_1 + 0x10) + 0x314), *pfVar1 <= 0.0)) {
    FUN_00492e69(auStack_10,&stack0x00000004);
    FUN_0048f7f6();
    fVar4 = (float10)_CIsqrt();
    fVar2 = (float)fVar4;
    iVar3 = *(int *)(param_1 + 0x10);
    if (fVar2 <= *(float *)(iVar3 + 0x368)) {
      if ((*(float *)(iVar3 + 0x368) <= fVar2) || (fVar2 <= *(float *)(iVar3 + 0x35c))) {
        if (*(float *)(iVar3 + 0x35c) < _DAT_00dfbec0) {
          return (float10)*(float *)(iVar3 + 0x354);
        }
        fVar2 = (*(float *)(iVar3 + 0x360) - *(float *)(iVar3 + 0x354)) *
                (fVar2 / *(float *)(iVar3 + 0x35c)) + *(float *)(iVar3 + 0x354);
      }
      else {
        fVar2 = ((fVar2 - *(float *)(iVar3 + 0x35c)) /
                (*(float *)(iVar3 + 0x368) - *(float *)(iVar3 + 0x35c))) *
                (*(float *)(iVar3 + 0x36c) - *(float *)(iVar3 + 0x360)) + *(float *)(iVar3 + 0x360);
      }
      fVar4 = (float10)fVar2;
    }
    else {
      fVar4 = (float10)*(float *)(iVar3 + 0x36c);
    }
  }
  else {
    fVar4 = (float10)((*pfVar1 / (float)_DAT_00d44520) * in_stack_00000010);
  }
  return fVar4;
}


