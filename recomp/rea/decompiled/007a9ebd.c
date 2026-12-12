// 007a9ebd FUN_007a9ebd [[007a9ebd, 007a9f00]]

void __thiscall FUN_007a9ebd(int *param_1,int param_2)

{
  int iVar1;
  float10 fVar2;
  float10 fVar3;
  
  iVar1 = param_1[0xa4];
  param_1[0xad] = param_2;
  fVar2 = (float10)(**(code **)(*param_1 + 0x1a0))(iVar1);
  fVar3 = (float10)(**(code **)(*param_1 + 0x1a0))(param_1[0xad] + iVar1);
  param_1[0xae] = (int)(float)(fVar3 / (float10)(float)fVar2);
  return;
}


