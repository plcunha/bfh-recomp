import math
def norm(v):
    l=math.sqrt(sum(x*x for x in v)); return [x/l for x in v]
def cross(a,b): return [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]]
def m4(layout, eye, at, up):
    f3 = norm([at[i]-eye[i] for i in range(3)])
    R = norm(cross(up, f3))
    U = cross(f3, R)
    s = -1.0 if layout==21 else 1.0
    return [[s*R[0],s*R[1],s*R[2],0],[s*U[0],s*U[1],s*U[2],0],
            [f3[0],f3[1],f3[2],0],[eye[0],eye[1],eye[2],1]]
meas=[[0.707107,0.0,-0.707107,0.0],
      [0.366508,0.855186,0.366508,0.0],
      [0.604708,-0.518321,0.604708,0.0],
      [221.0,-130.0,221.0,1.0]]
M=m4(20,(221.,-130.,221.),(256.,-160.,256.),(0.,1.,0.))
for i in range(4):
    print(i, ' '.join('%+9.6f'%x for x in M[i]), '  | meas', ' '.join('%+9.6f'%x for x in meas[i]))
# PC50 pose in the game convention
P=m4(20,(700.,500.,700.),(256.,165.,256.),(0.,1.,0.))
print('\nPC50 pose, layout 20:')
for r in P: print('  ', ' '.join('%+9.6f'%x for x in r))
# cull test: terrain corners vs view dir
def dot(a,b): return sum(a[i]*b[i] for i in range(3))
eye=(700.,500.,700.); fwd=[P[2][i] for i in range(3)]   # -row2 = view direction
print('\nview dir =', ['%+.4f'%x for x in fwd])
for c in [(0,0,0),(512,0,0),(0,0,512),(512,0,512),(256,100,256),(256,217,256)]:
    v=[c[i]-eye[i] for i in range(3)]
    print(' corner',c,' dist=%.1f'%math.sqrt(dot(v,v)),' view-z=%+.1f'%dot(v,fwd), 'x=%+.1f'%dot(v,P[0]), 'y=%+.1f'%dot(v,P[1]))
