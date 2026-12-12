// 006f23f7 FUN_006f23f7 [[006f23f7, 006f2454]]

void __thiscall FUN_006f23f7(int *param_1,int param_2)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  
  if ((param_1[9] != 0) && (iVar3 = (**(code **)(*param_1 + 0xc4))(), param_2 <= iVar3)) {
    (**(code **)(*param_1 + 0xc4))();
    cVar2 = FUN_006f2754();
    if (cVar2 != '\0') {
      piVar1 = (int *)param_1[9];
      uVar4 = (**(code **)(*piVar1 + 0xe8))();
      if (param_2 < 1) {
        param_2 = 1;
      }
      (**(code **)(*piVar1 + 0xfc))(param_2,uVar4);
      FUN_006569a5(param_2,uVar4);
    }
  }
  return;
}


