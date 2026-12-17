"""Find walkable approaches to four real pits in the painted river mask."""
import json,sys
from collections import deque
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import room_masks

def routes():
    mask=room_masks.load('arena_forest_river')
    def tile(x,y):
        x=round(x);y=round(y)
        return mask[y*512+x] if 0<=x<512 and 0<=y<512 else 0
    def safe(x,y):
        return all(tile(x+dx,y+dy)==1 for dx,dy in [(0,0),(-8,0),(8,0),(0,-4),(0,4),(-5,-3),(5,-3),(-5,3),(5,3)])
    start=(160,170);queue=deque([start]);parent={start:None};targets={}
    directions={'e':(42.4,0),'s':(0,29.7),'ne':(33.18,-16.59),'n':(0,-29.7)}
    while queue and len(targets)<4:
        point=queue.popleft()
        for name,(dx,dy) in directions.items():
            landing=(point[0]+dx*.85,point[1]+dy*.85)
            deep_pit=all(tile(landing[0]+ox,landing[1]+oy)==2 for ox,oy in [(0,0),(-16,0),(16,0),(0,-7),(0,7)])
            clear_lane=all(tile(point[0]+dx*t/20+ox,point[1]+dy*t/20+oy)in(1,2)for t in range(21)for ox,oy in [(0,0),(-8,0),(8,0),(0,-4),(0,4)])
            if name not in targets and deep_pit and clear_lane:
                path=[];node=point
                while node is not None:path.append([node[0]-256,node[1]-256]);node=parent[node]
                targets[name]=list(reversed(path))
        for dx,dy in [(4,0),(-4,0),(0,4),(0,-4)]:
            node=(point[0]+dx,point[1]+dy)
            if node not in parent and safe(*node):parent[node]=point;queue.append(node)
    return targets
if __name__=='__main__':print(json.dumps(routes()))
