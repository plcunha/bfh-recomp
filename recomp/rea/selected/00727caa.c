// 00727caa FUN_00727caa [[00727caa, 00727dc4]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __thiscall FUN_00727caa(int param_1,int *param_2,int param_3)

{
  char cVar1;
  int iVar2;
  int *piVar3;
  int *piVar4;
  float10 fVar5;
  
  if (param_2 == (int *)0x0) {
    return (int *)0x0;
  }
  cVar1 = FUN_007277dc(param_2);
  iVar2 = (**(code **)(*param_2 + 0x88))();
  if (*(int *)(iVar2 + 0x14) == 0) {
    if (cVar1 == '\0') {
      piVar3 = (int *)(**(code **)(*DAT_011fd0ac + 0x14))(param_2,0,0);
      (**(code **)(*piVar3 + 0x80))(param_3);
      goto LAB_00727d8c;
    }
  }
  else if (cVar1 == '\0') {
    FUN_004ebdce();
    iVar2 = *DAT_0116f628;
    FUN_0044e15a(param_3 + 0x30);
    piVar3 = (int *)(**(code **)(iVar2 + 0x134))(param_2);
    goto LAB_00727d8c;
  }
  piVar3 = (int *)(**(code **)(*param_2 + 0x50))();
  (**(code **)(*piVar3 + 0x80))(param_3);
  piVar4 = (int *)(**(code **)(*piVar3 + 0xc))(DAT_00e997fc);
  (**(code **)(*piVar4 + 0xf4))(1);
  (**(code **)(*piVar3 + 0x1c))();
  if ((int *)piVar3[0x13] != (int *)0x0) {
    (**(code **)(*(int *)piVar3[0x13] + 0x160))();
  }
  FUN_006f0f24(piVar3);
LAB_00727d8c:
  if ((piVar3 != (int *)0x0) &&
     (fVar5 = (float10)(**(code **)(*(int *)(*(int *)(param_1 + 0xc) + 0x1c4) + 0x1f8))(),
     (float10)_DAT_00d7888c < fVar5)) {
    (**(code **)(*piVar3 + 0x54))(2,0x402);
  }
  return piVar3;
}


