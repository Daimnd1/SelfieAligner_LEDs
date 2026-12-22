// Orthographic triangle rasterizer. Coordinates in mm, Z toward the lens.
const canvas=$('scene'), ctx=canvas.getContext('2d'), tau=Math.PI*2;
let covered=true,yaw=.85,pitch=.24,zoom=1,split=0,levels=[0,0,0],pending=false;
function redraw(){
    if(!pending) requestAnimationFrame(()=>{pending=false;render()});
    pending=true;
}
function render(){
    const ratio=Math.min(2,devicePixelRatio+0.5,1500/canvas.clientWidth);
    const w=canvas.width=Math.round(canvas.clientWidth*ratio);
    const h=canvas.height=Math.round(canvas.clientHeight*ratio);
    if(!w||!h)return;
    const img=ctx.createImageData(w,h), pixels=new Uint32Array(img.data.buffer);
    const depth=new Float32Array(w*h).fill(-1e5);
    const scale=Math.min(w/(183+split*120),h/(134+split*24))*zoom;
    const cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch);
    let lights=[];
    let axis=0;
    function project(x,y,z){
        if(axis===1)[x,y,z]=[z,y,x];
        if(axis===2)[x,y,z]=[x,z,y];
        z+=split?-6:3;
        const q=z*cy-x*sy;
        return [w/2+scale*(x*cy+z*sy),h*.52+scale*(sp*q-cp*y),q*cp+sp*y];
    }
    function triangle(a,b,c,color,shine=0){
        const dx=b[0]-a[0],dy=b[1]-a[1],dz=(b[2]-a[2])*scale;
        const ex=c[0]-a[0],ey=c[1]-a[1],ez=(c[2]-a[2])*scale;
        const det=dx*ey-dy*ex;
        if(Math.abs(det)<.00001)return;
        const nx=(dy*ez-dz*ey)/det,ny=(dz*ex-dx*ez)/det;
        const len=Math.sqrt(nx*nx+ny*ny+1);
        const diff=Math.max(0,(-.42*nx-.78*ny+.46)/len);
        const spec=Math.pow(Math.max(0,(-.27*nx-.42*ny+.866)/len),22)*70;
        const k=.48+.78*diff+.22*Math.pow(1-1/len,3)+shine;
        const channel=v=>Math.min(255,(v&255)*k+spec)|0;
        const rgba=0xff000000|channel(color>>16)|(channel(color>>8)<<8)|(channel(color)<<16);
        const lo=Math.max(0,Math.ceil(Math.min(a[0],b[0],c[0]))),hi=Math.min(w-1,Math.max(a[0],b[0],c[0]));
        const top=Math.max(0,Math.ceil(Math.min(a[1],b[1],c[1]))),bottom=Math.min(h-1,Math.max(a[1],b[1],c[1]));
        for(let y=top;y<=bottom;y++){
            let u=((lo-a[0])*ey-(y-a[1])*ex)/det,v=((y-a[1])*dx-(lo-a[0])*dy)/det;
            for(let x=lo,i=y*w+x;x<=hi;x++,i++,u+=ey/det,v-=dy/det){
                if(u<0||v<0||u+v>1)continue;
                const z=a[2]+(u*dz+v*ez)/scale;
                if(z>=depth[i]){depth[i]=z;pixels[i]=rgba}
            }
        }
    }
    function quad(a,b,c,d,col,s){triangle(a,b,c,col,s);triangle(a,c,d,col,s)}
    function box(x,y,z,width,height,length,col,bevel=0){
        let prev;
        const a=width/2,b=height/2,r=Math.min(bevel,a,b,length/2);
        for(let [zz,inset] of [[-length/2,r],[-length/2+r,0],[length/2-r,0],[length/2,r]]){
            const u=a-inset,v=b-inset,t=Math.min(u,v,r*.7);
            const ring=[[-u+t,v],[u-t,v],[u,v-t],[u,-v+t],[u-t,-v],[-u+t,-v],[-u,-v+t],[-u,v-t]].map(([i,j])=>project(x+i,y+j,z+zz));
            for(let i=0;i<8;i++){
                let j=(i+1)%8;
                if(prev)quad(prev[i],prev[j],ring[j],ring[i],col);
                if(Math.abs(zz)==length/2)triangle(project(x,y,z+zz),ring[i],ring[j],col);
            }
            prev=ring;
        }
    }
    function lathe(x,y,z,profile,n=56){
        let prev;
        for(let [r,d,col,s] of profile){
            let ring=[];
            for(let i=0;i<n;i++) ring.push(project(x+r*Math.cos(i*tau/n),y+r*Math.sin(i*tau/n),z+d));
            if(prev)for(let i=0;i<n;i++){
                const j=(i+1)%n;
                quad(prev[i],prev[j],ring[j],ring[i],col,s);
            }
            prev=ring;
        }
    }
    function tube(x,y,z,r,l,col,n=40){
        lathe(x,y,z,[[0,0],[r,0,col],[r,l,col],[0,l,col]],n);
    }
    const steel=0xb3c3cb,ink=0x19242e,grey=0x435160,mint=0x41cfb0,board=0x12655d;
    const rear=-51-48*split, front=47+32*split;
    const black=0x282629,edge=0x383639,trim=0x181719,gold=0xc49a50;
    // Circular or rounded-square cross sections joined along the local axis.
    function shell(z,profile,x=0,y=0){
        let prev;
        for(const [r,corner,d,color] of profile){
            const ring=[];
            for(let i=0;i<96;i++){
                const angle=i*tau/96;
                const u=Math.cos(angle),v=Math.sin(angle);
                const a=Math.max(Math.abs(u),Math.abs(v)),b=Math.min(Math.abs(u),Math.abs(v));
                const t=r-corner;
                const k=b*r/a<=t?r/a:t*(a+b)+Math.sqrt(Math.max(0,corner*corner-t*t*(a-b)*(a-b)));
                ring.push(project(x+k*u,y+k*v,z+d));
            }
            if(prev)for(let i=0;i<96;i++){
                let j=(i+1)%96;
                quad(prev[i],prev[j],ring[j],ring[i],color);
            }
            prev=ring;
        }
    }
    // The mounting plates belong to the camera. The robot wrist is omitted.
    const sage=0xa6bdb6, alloy=0xb6c8c8, rose=0xe6bbb3;
    box(0,0,0,44,34,73,0xdedcdb,1.5);
    box(0,0,-35,45,35,3.2,trim,.65);
    box(0,0,rear,46,36,29,rose,1.5);
    box(0,0,rear-14,45.6,35.6,2,0x956e68,.6);
    box(0,0,rear-14.7,45.3,35.3,1.5,0xf2cdc4,.7);
    for(const y of [-11,11])tube(0,y,rear-15.6,.62,.2,grey,16);
    const bracketEnd=23, bracketBack=-65;
    box(0,-19,-21,62+26*split,3,88,alloy,.5);
    box(0,-25,-24,32,9,72,0xc5a994,1);
    for(const side of [-1,1]){
        const x=side*(31+split*13);
        box(x,-2,-21,2,31,88,alloy,.45);
        box(x,-18,-21,2.2,1,88,grey,.2);
        // Extrude the tapered lower flange along X.
        const outline=[[bracketBack,-18.5],[bracketEnd,-18.5],[bracketEnd,-28],
            [10,-38],[-56,-38],[bracketBack,-29]];
        const face=dx=>outline.map(([z,y])=>project(x+dx,y,z));
        const a=face(-1),b=face(1);
        for(let i=0;i<a.length;i++){
            const j=(i+1)%a.length;
            quad(a[i],a[j],b[j],b[i],0x849899);
            for(const panel of [a,b])triangle(panel[0],panel[i],panel[j],alloy);
        }
        axis=2;
        for(const z of [-56,-37,-18,1,13]){
            tube(side*(26+split*13),z,-21,2.1,4,grey,24);
            tube(side*(26+split*13),z,-21.15,1.35,4.3,steel,16);
        }
        axis=0;
    }
    // Rasterize the two-line marking against the same depth buffer as the shell.
    function mark(x,y,z,dx,dz,width){
        const label=document.createElement('canvas');
        label.width=256;label.height=144;
        const pen=label.getContext('2d');
        pen.font='bold 68px Arial';pen.textAlign='center';
        pen.fillText('Selfie',128,58);pen.fillText('Aligner',128,122);
        const mask=pen.getImageData(0,0,256,144).data;
        for(let j=0;j<144;j++)for(let i=0;i<256;i++){
            if(mask[4*(j*256+i)+3]<128)continue;
            const u=(i-128)*width/256;
            const [px,py,d]=project(x+dx*u,y+(72-j)*width/256,z+dz*u);
            const k=Math.round(py)*w+Math.round(px);
            if(px>=0&&px<w-1&&d>=depth[k]-.5)pixels[k]=0xff292529;
        }
    }
    if(split){
        const z=-37-19*split;
        box(0,0,z,42,32,1.6,board);
        box(0,0,z+2.5,21,8,3,ink,.7);
        for(let i=-7;i<=7;i+=2)for(let y of [-5,5])box(i*1.27,y,z+1.2,1,2.6,1,steel);
        for(let x of [-15,15])tube(x,0,z,3.2,7,grey);
        for(let x=-15;x<=15;x+=5)box(x,10,z+1,3,3,2,0xd5a35f);
    }
    if(split){
        tube(0,0,36.5,13,1.4,steel);
        tube(0,0,37.9,11,1.1,ink);
        tube(0,0,39,7,.5,0x133745);
        box(0,0,39.65,7.4,5,.2,0x397584);
    }
    // Recessed front plate, optical barrel, knurled focus ring
    const closed=covered&&!split;
    if(covered){
        const z=front+split*43;
        shell(z,[[22,1,-24],[36,13,-24,sage],[39,16,-23,sage],[41,18,-20,sage],
            [41,18,-18,0xc3dbd0],[40.6,17.6,-17.6,grey],[41,18,-17.2,sage],
            [41,18,10,sage],[40,17,11,sage],[35,35,11,edge],[35,35,-16,edge],[22,1,-24,sage]]);
        // Dark rubber lip around the inset grey faceplate.
        shell(z,[[39,16,9],[41.5,18.5,10,trim],[42,19,11,edge],[42,19,14,black],
            [41,18,15,edge],[38,15,15,black],[37,14,14,edge],[37,14,12,trim],
            [33.6,33.6,12,0x929092],[33,33,11.4,grey],[33,33,8,edge],[39,16,9,trim]]);
        for(const sign of [-1,1])box(0,sign*19.5,z-23.9,44,5,.4,sage);
        for(const x of [-29,29])for(const y of [-29,29]){
            tube(x,y,z+12.02,2.75,.1,trim,32);
            tube(x,y,z+12.13,2.24,.2,0xaaa7a4,24);
            tube(x,y,z+12.34,1.05,.1,edge,6);
        }
        if(Math.abs(sy)>.12)mark(-Math.sign(sy)*41.1,0,z-3,0,Math.sign(sy),26);
    }
    if(cy<-.12)mark(0,0,rear-15.55,-1,0,24);
    shell(front,[[0,0,-10],[34,10,-10,trim],[36,12,-8,black],[36,12,1,black],[35,11,2,edge],[0,0,2,closed?0x26212b:0x154744]]);
    if(!closed)for(let x of [-31,31])for(let y of [-31,31]){
        tube(x,y,front+2,1.55,1,steel,20);
        tube(x,y,front+3,.9,.08,ink,6);
    }
    lathe(0,0,front,[[0,2],[26,2,ink],[26,3,grey],[24,4,steel],[15,4,ink],[15,7,grey],[13,8,steel],[13,11,ink],[12,12,grey],[10,12,ink],[9,11,steel],[8,10,0x111f36],[6,11,0x225477],[4,11.6,0x122d4d],[0,12,0x070e1e]],80);
    for(let i=0;i<56;i++)tube(13*Math.cos(i*tau/56),13*Math.sin(i*tau/56),front+7.5,.47,3.5,grey,6);
    tube(-3,3,front+12,1.1,.04,0x8acbef,16);
    tube(-4.7,1,front+12,.45,.04,steel,12);
    function lamp(x,y,z,r,group){
        const value=levels[group]/100,red=group===0;
        tube(x,y,z,r*1.23,.6,0xbb9142,16);
        const glass=red?0xbc1a2a:0x7896aa;
        lathe(x,y,z,[[0,.6],[r,.6,ink],[r,1.6,glass,value],[.84*r,2.2,glass,value],[.55*r,2.65,red?0xf34039:0xa6bfce,value*.65],[0,2.8,red?0xfd6354:steel,value*1.8]],16);
        if(value)lights.push([...project(x,y,z+2.8),r,value,red]);
    }
    layout.forEach(([x,y],i)=>lamp(x,y,front+2.1,2.5,i<24?2:1));
    for(let i=0;i<24;i++)lamp(21*Math.cos(i*tau/24),21*Math.sin(i*tau/24),front+4,1.95,0);
    if(closed){
        const red=levels[0]/100;
        lathe(0,0,front,[[18,4],[18,7,0x634649,red],[19,8,0xd6a7af,red],[23,8,0xe0b5bc,red],[24,7,0x895e65,red],[24,4,0x512026]],80);
        lights=lights.filter(l=>!l[5]);
        if(red)for(let i=0;i<72;i++)lights.push([...project(21*Math.cos(i*tau/72),21*Math.sin(i*tau/72),front+8.1),2.35,red*.62,true]);
    }
    ctx.putImageData(img,0,0);
    ctx.globalCompositeOperation='lighter';
    for(let [x,y,z,r,v,red] of lights){
        if(cy*cp<.03||depth[Math.round(y)*w+Math.round(x)]>z+1)continue;
        let radius=scale*r*3.7;
        let g=ctx.createRadialGradient(x,y,0,x,y,radius);
        const c=red?'255,28,18':'188,227,255';
        g.addColorStop(0,'rgba(255,255,255,'+v+')');
        for(let [f,a] of [[.13,.76],[.26,.33],[.5,.09],[1,0]])g.addColorStop(f,'rgba('+c+','+a*v+')');
        ctx.fillStyle=g;ctx.fillRect(x-radius,y-radius,2*radius,2*radius);
    }
    ctx.globalCompositeOperation='source-over';
}
let last;
canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);last=[e.clientX,e.clientY]};
canvas.onpointermove=e=>{
    if(!last)return;
    yaw+=(e.clientX-last[0])*.009;
    pitch=Math.max(-1.5,Math.min(1.5,pitch+(e.clientY-last[1])*.009));
    last=[e.clientX,e.clientY];redraw();
};
canvas.onlostpointercapture=()=>last=null;
canvas.onwheel=e=>{e.preventDefault();zoom=Math.min(2.5,Math.max(.5,zoom*Math.exp(-e.deltaY*.001)));redraw()};
new ResizeObserver(redraw).observe(canvas);
