// 006ee49b FUN_006ee49b [[006ee49b, 006ee4d3]]

float10 __thiscall FUN_006ee49b(int param_1,float param_2,undefined4 param_3)

{
  char cVar1;
  float10 fVar2;
  
  if ((*(int *)(param_1 + 0x24) != 0) &&
     (cVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0x100))(), cVar1 != '\0')) {
    fVar2 = (float10)(**(code **)(**(int **)(param_1 + 0x24) + 0xac))(param_2,param_3);
    return fVar2;
  }
  return (float10)param_2;
}


