// 0078057b FUN_0078057b [[0078057b, 00780609]]

void __thiscall FUN_0078057b(int *param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  short sVar4;
  int *piVar5;
  undefined4 unaff_retaddr;
  
  FUN_0092b913(param_2);
  iVar1 = param_1[9];
  for (piVar5 = (int *)(**(code **)(*param_1 + 0xec))(); piVar5 != (int *)0x0;
      piVar5 = (int *)piVar5[0xe]) {
    sVar4 = (**(code **)(*piVar5 + 0x10c))();
    if ((-1 < sVar4) &&
       (iVar2 = *(int *)(iVar1 + 600), iVar3 = *(int *)(iVar1 + 0x254),
       sVar4 = (**(code **)(*piVar5 + 0x10c))(), (int)sVar4 < iVar2 - iVar3 >> 2)) {
      sVar4 = (**(code **)(*piVar5 + 0x10c))();
      iVar2 = *(int *)(*(int *)(*(int *)(iVar1 + 0x254) + sVar4 * 4) + 0x24);
      if (iVar2 < 0) {
        (**(code **)(*piVar5 + 0x108))(unaff_retaddr);
      }
      else {
        (**(code **)(*piVar5 + 0x108))(iVar2);
      }
    }
  }
  return;
}


