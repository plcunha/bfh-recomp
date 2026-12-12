// 00813f05 FUN_00813f05 [[00813f05, 0081401b]]

uint __thiscall FUN_00813f05(int *param_1,byte *param_2,uint param_3)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  uint in_EAX;
  uint uVar5;
  uint uVar6;
  byte bVar7;
  byte *pbVar8;
  byte *pbVar9;
  
  if ((param_3 == 0) || ((char)param_1[8] != '\0')) {
LAB_00813f59:
    uVar6 = in_EAX & 0xffffff00;
  }
  else {
    in_EAX = param_1[1] << 3;
    if (in_EAX < param_1[5] + param_3) {
      if (((char)param_1[3] == '\0') || (uVar6 = param_1[7], uVar6 == 0)) {
LAB_00813f4e:
        *(undefined1 *)(param_1 + 8) = 1;
        param_1[9] = 1;
        goto LAB_00813f59;
      }
      uVar5 = param_3 >> 3;
      if (param_3 >> 3 <= uVar6) {
        uVar5 = uVar6;
      }
      FUN_00813ed1(uVar5);
    }
    else {
      in_EAX = param_1[2];
      if ((in_EAX != 0) && (in_EAX < param_1[5] + param_3)) goto LAB_00813f4e;
    }
    uVar6 = param_1[5];
    pbVar9 = (byte *)(((uVar6 + param_3) - 1 >> 3) + *param_1);
    pbVar8 = (byte *)((uVar6 >> 3) + *param_1);
    bVar1 = *pbVar9;
    bVar3 = (byte)uVar6 & 7;
    bVar7 = (byte)(0xff >> (-(char)(uVar6 + param_3) & 7U));
    *pbVar8 = (byte)(0xff >> (8 - bVar3 & 0x1f)) & *pbVar8 | *param_2 << bVar3;
    bVar4 = *param_2;
    while (pbVar8 = pbVar8 + 1, pbVar8 <= pbVar9) {
      param_2 = param_2 + 1;
      bVar2 = *param_2;
      *pbVar8 = bVar4 >> (8 - bVar3 & 0x1f) | bVar2 << bVar3;
      bVar4 = bVar2;
    }
    *pbVar9 = bVar7 & *pbVar9 | ~bVar7 & bVar1;
    param_1[5] = param_1[5] + param_3;
    uVar6 = param_1[5];
    if ((uint)param_1[6] < uVar6) {
      param_1[6] = uVar6;
    }
    uVar6 = CONCAT31((int3)(uVar6 >> 8),1);
  }
  return uVar6;
}


