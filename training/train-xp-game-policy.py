"""Original tiny game-policy network. Native XP inference has no Torch dependency."""
import functools,json,struct,sys,time
from pathlib import Path
import numpy as np
import torch
from torch import nn
torch.set_num_threads(4);torch.manual_seed(44)
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
lines=((0,1,2),(3,4,5),(6,7,8),(0,3,6),(1,4,7),(2,5,8),(0,4,8),(2,4,6))
states={}
@functools.lru_cache(None)
def solve(board,turn):
    for a,b,c in lines:
        if board[a] and board[a]==board[b]==board[c]:return 1 if board[a]==turn else -1
    if 0 not in board:return 0
    scores={}
    for cell,v in enumerate(board):
        if not v:
            child=list(board);child[cell]=turn;scores[cell]=-solve(tuple(child),-turn)
    best=max(scores.values());states[(board,turn)]=[cell for cell,score in scores.items() if score==best]
    return best
solve((0,)*9,1)
features=[];labels=[];legal=[]
for (board,turn),moves in states.items():
    f=np.zeros((9,3),np.float32)
    for i,v in enumerate(board):f[i,0 if not v else 1 if v==turn else 2]=1
    target=np.zeros(9,np.float32);target[moves]=1/len(moves)
    features.append(f.reshape(-1));labels.append(target);legal.append([v==0 for v in board])
x=torch.tensor(np.array(features));y=torch.tensor(np.array(labels));mask=torch.tensor(legal)
net=nn.Sequential(nn.Linear(27,64),nn.ReLU(),nn.Linear(64,64),nn.ReLU(),nn.Linear(64,9))
opt=torch.optim.Adam(net.parameters(),lr=.004);start=time.time()
for epoch in range(500):
    for batch in torch.randperm(len(x)).split(512):
        logits=net(x[batch]).masked_fill(~mask[batch],-1e9);loss=-(y[batch]*torch.log_softmax(logits,1)).sum(1).mean();opt.zero_grad();loss.backward();opt.step()
    if epoch%100==0:print(f'policy epoch {epoch}: {float(loss):.4f}',flush=True)
with torch.no_grad():
    pred=net(x).masked_fill(~mask,-1e9).argmax(1);accuracy=float((y[torch.arange(len(x)),pred]>0).float().mean())
with open(out/'POLICY.BIN','wb') as f:
    f.write(b'BWGAME01');f.write(struct.pack('<4I',27,64,64,9))
    for layer in net:
        if isinstance(layer,nn.Linear):f.write(layer.weight.detach().numpy().astype('<f4').tobytes());f.write(layer.bias.detach().numpy().astype('<f4').tobytes())
(out/'POLICY-TRAINING.json').write_text(json.dumps({'model':'original 27-64-64-9 neural policy','states':len(x),'epochs':500,'trainingData':'all reachable nonterminal boards; original minimax optimal-move teacher','greedyOptimalOnTrainingStates':accuracy,'seconds':round(time.time()-start,2),'license':'MIT','author':'Daniel Rydin','limitation':'task-specific neural network, not an LLM; training-state accuracy is not a general benchmark'},indent=2))
print('Exported policy; optimal training-state fraction',accuracy,flush=True)
