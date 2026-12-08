import socket,sys,time
# AZERTY : touche QEMU (position QWERTY) a envoyer pour chaque caractere
K={' ':'spc','.':'shift-comma',':':'dot','/':'shift-dot','a':'q','q':'a','z':'w','w':'z','m':'semicolon'}
for d in '0123456789':K[d]='shift-'+d
s=socket.socket(socket.AF_UNIX);s.connect(sys.argv[1])
def send(c):s.send((c+'\n').encode());time.sleep(0.3)
for a in sys.argv[2:]:
    t,v=a[:2],a[2:]
    if t=='S:':time.sleep(float(v))
    elif t=='K:':send('sendkey '+v)
    elif t=='D:':send('screendump '+v)
    elif t=='T:':
        for ch in v:send('sendkey '+K.get(ch,ch))
    elif t=='M:':dx,dy=v.split(',');send('mouse_move %s %s'%(dx,dy))
    elif t=='C:':send('mouse_button 1');send('mouse_button 0')
    elif t=='Q:':send('quit')
time.sleep(1)
