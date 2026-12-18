"""Original 32px pixel sprite training set and decoder, Daniel Rydin, MIT."""
import torch, numpy as np, random, sys
from PIL import Image,ImageDraw
from torch import nn
random.seed(43)
torch.manual_seed(43)
torch.set_num_threads(4)
# Palette roles: transparent, outline, primary, highlight, shade, glass, light, bark
def art(k,t):
 im=Image.new('L',(32,32));d=ImageDraw.Draw(im)
 def rect(x,y,X,Y,c,o=1):d.rectangle((x,y,X,Y),c,o)
 def disk(x,y,r,c,o=1):d.ellipse((x-r,y-r,x+r,y+r),c,o)
 def poly(p,c):d.polygon(p,c,1)
 a=round(t*3)
 if k==0:
  rect(5,13,26,29,6);rect(21,5,24,13,4);poly([(1,15),(15,2+a),(30,15)],2)
  rect(13,20,18,29,7);rect(7,18,11,23,5);rect(20,18,24,23,5);d.point((17,25),6)
 elif k==1:
  rect(13,14,18,30,7)
  for y in (16,11,6):poly([(15,y-5),(28+a,y+8),(3-a,y+8)],2 if y!=16 else 4)
 elif k==2:
  rect(15,10,16,30,7);poly([(15,27),(5,20),(11,20)],4)
  for x,y in [(15,6),(21,11),(18,17),(12,17),(9,11)]:disk(x,y,5+a//3,2)
  disk(15,11,4,6)
 elif k==3:
  poly([(11,21),(16,31),(21,21)],6)
  poly([(5,26),(8,17),(16,12),(24,17),(27,26),(16,22)],4)
  poly([(10,23),(10,10),(16,1),(22,10),(22,23)],2);disk(16,13,3,5)
 elif k==4:
  poly([(1,17),(7,15),(11,9+a),(21,9+a),(25,16),(30,18),(30,24),(1,24)],2)
  poly([(9,15),(12,10+a),(20,10+a),(23,15)],5);d.line((16,10,16,15),1)
  rect(1,19,4,21,6);d.line((6,18,25,18),3)
  for x in (8,23):disk(x,24,4,1);disk(x,24,2,6)
 elif k in (5,6):
  if k==5:
   for x in (10,21):poly([(x-5,14),(x-4,2),(x+5,10)],2)
  else:
   for x in (10,21):d.ellipse((x-3,1,x+3,17),2,1);d.line((x,4,x,10),3,2)
  d.ellipse((4,9-a,27,29),2,1)
  for x in (10,21):disk(x,17,2,1);d.point((x,16),6)
  poly([(13,20),(18,20),(15,23)],4)
  for y in (21,24):d.line((2,y,9,22),1);d.line((22,22,29,y),1)
 elif k==7:
  rect(13,2,17,7,7);disk(15,3,2,6);rect(4,6,27,20,2);rect(7,10,24,16,1)
  for x in (11,20):disk(x,13,2,5)
  rect(9,21,22,28,4);rect(12,23,19,25,6)
  for x in (5,24):rect(x,22,x+2,29,2)
 elif k==8:
  poly([(1,22),(30,22),(25,29),(6,29)],2);d.line((15,2,15,22),1,2)
  poly([(13,4),(13,20),(2,20)],6);poly([(17,6),(17,20),(28,20)],3)
 elif k==9:
  rect(4,16,27,29,2)
  for x in (6,16,25):
   y=10 if x!=16 else 6
   rect(x-4,y,x+4,25,2);poly([(x-5,y),(x,y-6),(x+5,y)],4);rect(x-1,y+3,x+1,y+7,5)
  rect(13,21,19,29,7)
 elif k==10:
  poly([(3,7),(14,16),(3,25)],4);d.ellipse((8,7-a,30,24+a),2,1);disk(24,14,2,6);d.point((24,14),1)
  poly([(13,16),(20,16),(14,22)],3)
 else:
  disk(15,17,12,2);disk(15,17,8,3);disk(15,17,6,2)
  for x in (11,19):disk(x,15,1,1)
  d.arc((10,15,20,22),0,180,1,2)
 return np.array(im).flatten()
dev='cuda' if torch.cuda.is_available() else 'cpu'
X=[];Y=[]
for k in range(12):
 for a in range(-3,4):
  X.append([int(i==k) for i in range(12)]+[a/3])
  Y.append(art(k,a/3))
x=torch.tensor(X,dtype=torch.float,device=dev)
y=torch.tensor(np.array(Y),dtype=torch.long,device=dev)
net=nn.Sequential(nn.Linear(13,64),nn.ReLU(),nn.Linear(64,64),nn.ReLU(),nn.Linear(64,8192)).to(dev)
opt=torch.optim.Adam(net.parameters(),lr=.01)
for step in range(400):
 z=net(x).view(-1,1024,8)
 loss=nn.functional.cross_entropy(z.flatten(0,1),y.flatten())
 opt.zero_grad();loss.backward();opt.step()
print('pixel accuracy',float((z.argmax(2)==y).float().mean()))
with open(sys.argv[1],'wb') as f:
 for v in net.parameters(): f.write(v.detach().cpu().numpy().astype('<f4').tobytes())
