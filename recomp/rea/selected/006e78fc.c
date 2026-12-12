// 006e78fc FUN_006e78fc [[006e78fc, 006e7a87]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __thiscall FUN_006e78fc(int param_1)

{
  float fVar1;
  int iVar2;
  float *pfVar3;
  float10 fVar4;
  float in_stack_00000010;
  float fVar5;
  undefined1 auStack_18 [12];
  float fStack_c;
  float fStack_8;
  
  if ((0.0 < in_stack_00000010) &&
     (pfVar3 = (float *)(*(int *)(param_1 + 0x10) + 0x314), 0.0 < *pfVar3)) {
    return (float10)((*pfVar3 / (float)_DAT_00d44520) * in_stack_00000010);
  }
  FUN_00492e69(auStack_18,&stack0x00000004);
  FUN_0048f7f6();
  fVar4 = (float10)_CIsqrt();
  in_stack_00000010 = (float)fVar4;
  iVar2 = *(int *)(param_1 + 0x10);
  if (in_stack_00000010 <= *(float *)(iVar2 + 0x368)) {
    if ((*(float *)(iVar2 + 0x368) <= in_stack_00000010) ||
       (in_stack_00000010 <= *(float *)(iVar2 + 0x35c))) {
      if (*(float *)(iVar2 + 0x35c) < _DAT_00dfbec0) {
        fVar5 = *(float *)(iVar2 + 0x358);
        fVar1 = *(float *)(iVar2 + 0x354);
        goto LAB_006e7a75;
      }
      in_stack_00000010 = in_stack_00000010 / *(float *)(iVar2 + 0x35c);
      pfVar3 = (float *)(iVar2 + 0x358);
      fStack_8 = (*(float *)(iVar2 + 0x360) - *(float *)(iVar2 + 0x354)) * in_stack_00000010 +
                 *(float *)(iVar2 + 0x354);
      fStack_c = *(float *)(iVar2 + 0x364) - *pfVar3;
    }
    else {
      pfVar3 = (float *)(iVar2 + 0x364);
      in_stack_00000010 =
           (in_stack_00000010 - *(float *)(iVar2 + 0x35c)) /
           (*(float *)(iVar2 + 0x368) - *(float *)(iVar2 + 0x35c));
      fStack_8 = (*(float *)(iVar2 + 0x36c) - *(float *)(iVar2 + 0x360)) * in_stack_00000010 +
                 *(float *)(iVar2 + 0x360);
      fStack_c = *(float *)(iVar2 + 0x370) - *pfVar3;
    }
    in_stack_00000010 = fStack_c * in_stack_00000010 + *pfVar3;
    fVar1 = fStack_8;
    fVar5 = in_stack_00000010;
  }
  else {
    fVar1 = *(float *)(iVar2 + 0x36c);
    fVar5 = *(float *)(iVar2 + 0x370);
  }
LAB_006e7a75:
  fVar4 = (float10)FUN_006e5dda(fVar1,fVar5);
  return fVar4;
}


