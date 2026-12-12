// 006eeeba FUN_006eeeba [[006eeeba, 006eeef2]]

int * __thiscall FUN_006eeeba(int param_1,char param_2)

{
  char cVar1;
  int *piVar2;
  
  if (*(int *)(param_1 + 0x7c) == 0) {
    piVar2 = (int *)0x0;
  }
  else {
    piVar2 = *(int **)(*(int *)(param_1 + 0x7c) + 4);
  }
  if ((((piVar2 == (int *)0x0) || (cVar1 = (**(code **)(*piVar2 + 0x70))(), cVar1 == '\0')) &&
      (*(char *)(param_1 + 100) == '\0')) && (param_2 == '\0')) {
    piVar2 = (int *)0x0;
  }
  return piVar2;
}


