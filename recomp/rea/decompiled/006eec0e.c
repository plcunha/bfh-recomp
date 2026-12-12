// 006eec0e FUN_006eec0e [[006eec0e, 006eecc7]]

void __thiscall FUN_006eec0e(int *param_1,int *param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  int *piVar4;
  
  iVar2 = (**(code **)(*param_1 + 0xc4))();
  if (param_2[2] <= iVar2) {
    (**(code **)(*param_1 + 0xc4))();
    cVar1 = FUN_006f2754();
    if ((cVar1 != '\0') && (iVar2 = (**(code **)(*param_1 + 0xd4))(), *param_2 <= iVar2)) {
      (**(code **)(*param_1 + 0xd4))();
      cVar1 = FUN_006f2754();
      if (cVar1 != '\0') {
        if (((int *)param_1[5] != (int *)0x0) &&
           (cVar1 = (**(code **)(*(int *)param_1[5] + 0x98))(param_2[1]), cVar1 == '\0')) {
          return;
        }
        iVar2 = *param_1;
        piVar4 = param_1 + 0x23;
        for (iVar3 = 7; iVar3 != 0; iVar3 = iVar3 + -1) {
          *piVar4 = *param_2;
          param_2 = param_2 + 1;
          piVar4 = piVar4 + 1;
        }
        *(undefined1 *)(param_1 + 0x21) = 1;
        (**(code **)(iVar2 + 0x28))(param_1[0x28]);
        (**(code **)(*param_1 + 0x70))((char)param_1[0x29]);
        FUN_006eda4e(param_1[0x27]);
      }
    }
  }
  return;
}


