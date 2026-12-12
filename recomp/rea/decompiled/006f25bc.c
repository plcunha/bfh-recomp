// 006f25bc FUN_006f25bc [[006f25bc, 006f26a4]]

void __thiscall FUN_006f25bc(int param_1,int param_2,int *param_3,char param_4)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  
  if ((param_4 == '\0') &&
     (((param_2 != 6 ||
       (cVar2 = (**(code **)(**(int **)(param_1 + 0x1d8) + 0x128))(), cVar2 == '\0')) &&
      (*(char *)(param_1 + 0x228) != '\0')))) {
    if (param_3 != (int *)0x0) {
      cVar2 = (**(code **)(*param_3 + 0x74))();
      if (cVar2 == '\0') {
        param_3 = (int *)(**(code **)(*(int *)(param_1 + 0x1c4) + 0x84))(0);
      }
      if (((param_3 != (int *)0x0) && (param_2 == 6)) &&
         ((iVar3 = (**(code **)(*param_3 + 0x270))(), iVar3 == 8 ||
          ((iVar3 == 0x21 || (iVar3 == 0x31)))))) {
        param_2 = FUN_0079ded0(6);
      }
    }
    piVar1 = (int *)(param_1 + 0x1d8);
    if ((((*piVar1 != 0) && (cVar2 = (**(code **)(*(int *)*piVar1 + 300))(), cVar2 != '\0')) &&
        (iVar3 = (**(code **)(*(int *)*piVar1 + 0xdc))(), iVar3 == 2)) && (param_2 == 7)) {
      param_2 = 8;
    }
    FUN_006f129a(param_2,param_3);
  }
  return;
}


