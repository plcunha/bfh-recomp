// 006eda8f FUN_006eda8f [[006eda8f, 006edacb]]

float10 __fastcall FUN_006eda8f(int param_1)

{
  int *piVar1;
  int iVar2;
  float10 fVar3;
  
  if (*(char *)(*(int *)(param_1 + 0x80) + 0x2ec) == '\0') {
    return (float10)*(float *)(param_1 + 0x4c);
  }
  piVar1 = (int *)FUN_00465d6f();
  if (piVar1 != (int *)0x0) {
    iVar2 = (**(code **)(*piVar1 + 0x7c))(0);
    if (iVar2 != 0) {
                    /* WARNING: Could not recover jumptable at 0x006edac2. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      fVar3 = (float10)(**(code **)(*(int *)(iVar2 + 0x1c4) + 0x24))();
      return fVar3;
    }
  }
  return (float10)0;
}


