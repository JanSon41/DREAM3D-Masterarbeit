"""Full, independent, double precision reference. No DREAM.3D bindings."""
import numpy as np
from scipy.spatial.transform import Rotation
N=18**3
HALF=(.75*(np.pi/4-np.sin(np.pi/4)))**(1/3)
GROUP=Rotation.create_group('O').as_quat()

def multiply(a,b):
    v,w=a[...,:3],a[...,3:]
    x,y=b[...,:3],b[...,3:]
    return np.concatenate((w*x+y*v+np.cross(v,x),w*y-(v*x).sum(-1,keepdims=True)),axis=-1)

def quat(e):
    return Rotation.from_euler('ZXZ',np.asarray(e).reshape(-1,3)).inv().as_quat().reshape(*e.shape[:-1],4)

def reduce_cubic(q,mis=False):
    """Minimum-angle orbit. Resolve exact FZ ties lexicographically."""
    s=GROUP.copy()
    s[:,:3]*=-1
    scores=np.abs(np.einsum('...i,ji->...j',q,s))
    best=scores.max(-1)
    def representative(p):
        p=np.where(p[...,3:]<0,-p,p)
        if mis:
            p[...,:3]=np.sort(np.abs(p[...,:3]),axis=-1)[...,::-1]
        return p
    out=representative(multiply(GROUP[scores.argmax(-1)],q))
    for ix in zip(*np.where((scores>=best[...,None]-1e-13).sum(-1)>1)):
        options=representative(multiply(GROUP[scores[ix]>=best[ix]-1e-13],q[ix]))
        out[ix]=min(options,key=lambda row:tuple(row.round(13)))
    return out

def bins(q,mis=False):
    p=reduce_cubic(q,mis)
    v=p[...,:3]
    length=np.linalg.norm(v,axis=-1)
    theta=2*np.arctan2(length,p[...,3])
    diff=np.where(theta<1e-3,theta**3/6*(1-theta**2/20+theta**4/840),theta-np.sin(theta))
    radius=np.cbrt(.75*diff)
    h=v*(radius/np.where(length==0,1,length))[...,None]
    u=9+9*h/HALF
    u=np.where(abs(u-u.round())<1e-11,u.round(),u)
    k=np.clip(np.floor(u).astype(int),0,17)
    return k@np.array([1,18,324]),theta

def geometry(vol,surface,directed,policy='incident'):
    """Zero-based contiguous feature IDs. directed maps (i,j) to area."""
    v=np.asarray(vol,float)
    s=np.asarray(surface,bool)
    if policy not in ('incident','interior','all') or v.shape!=s.shape or not np.all(np.isfinite(v)&(v>0)):
        raise ValueError('geometry')
    ids=np.flatnonzero(~s if policy!='all' else np.ones_like(s))
    edges=[]
    for (i,j),a in sorted(directed.items()):
        if not (0<=i<len(v) and 0<=j<len(v) and i!=j and np.isfinite(a) and a>0 and directed.get((j,i))==a):
            raise ValueError('invalid reciprocal edge')
        if i<j and (policy=='all' or (not (s[i] and s[j]) if policy=='incident' else not (s[i] or s[j]))):
            edges.append((i,j))
    if not len(ids) or not edges:
        raise ValueError('empty support')
    a=np.array([directed[e] for e in edges],float)
    return ids,v[ids]/v[ids].sum(),np.array(edges),a/a.sum()

def hist(idx,w):
    out=np.zeros((len(idx),N))
    np.add.at(out,(np.arange(len(idx))[:,None],idx),w)
    return out

def full(e,g):
    """e shape (number of independent states, grains, 3)."""
    ids,w,edges,a=g
    q=quat(e)
    ob,_=bins(q[:,ids])
    i,j=edges.T
    rel=multiply(q[:,i],q[:,j]*[-1,-1,-1,1])
    mb,angles=bins(rel,True)
    return hist(ob,w),hist(mb,a),ob,mb,angles

def error(h,t):
    return np.square(h-t).sum(axis=-1)
