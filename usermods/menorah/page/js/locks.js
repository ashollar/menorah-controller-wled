/* Settings: lock the remotes, lock the buttons on the box. This page always works, and the hard reset on the box too, which takes both locks off */
const LOCKS={lkr:{k:'lockR',on:'Unlock the remotes',off:'Lock the remotes',is:'Locked. Remotes can\'t change anything.',not:'Remotes can change the lights.',did:'Remotes locked',un:'Remotes unlocked'},
lkb:{k:'lockB',on:'Unlock the buttons',off:'Lock the buttons',is:'Locked. Only a hard reset still works: hold green and blue together for 10 seconds. It also takes the locks off.',not:'The buttons on the box can change the night, the timer, eco and brightness.',did:'Buttons locked',un:'Buttons unlocked'}};
const lockUi=()=>{for(const i in LOCKS){const q=LOCKS[i],on=!!S[q.k];press(i,on);$(i).textContent=tr(on?q.on:q.off);$(i+'t').textContent=tr(on?q.is:q.not)}};
for(const i in LOCKS)$(i).onclick=()=>{const q=LOCKS[i];S[q.k]=S[q.k]?0:1;ui();toast(tr(S[q.k]?q.did:q.un),null)};
