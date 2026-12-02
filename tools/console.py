#!/usr/bin/env python3
"""Consola local Companion. Ejecutar mediante maintenance.sh en el servidor."""
import argparse
import struct
import time
import hashlib
import serial

class Console:
    def __init__(self, port):
        self.port=serial.Serial(port=None,baudrate=115200,timeout=.1,write_timeout=3,exclusive=True)
        self.port.dtr=False
        self.port.rts=False
        self.port.port=port
        self.port.open()
        time.sleep(2)
        self.port.reset_input_buffer()
    def close(self):
        self.port.close()
    def exact(self,n,until):
        data=bytearray()
        while len(data)<n:
            if time.monotonic()>until:raise TimeoutError('Sin respuesta USB')
            data.extend(self.port.read(n-len(data)))
        return bytes(data)
    def request(self,data,wanted):
        if not 1<=len(data)<=176:raise ValueError('Trama fuera de limite')
        self.port.write(b'<'+struct.pack('<H',len(data))+data)
        self.port.flush()
        until=time.monotonic()+8
        while time.monotonic()<until:
            if self.exact(1,until)!=b'>':continue
            size=int.from_bytes(self.exact(2,until),'little')
            if not 1<=size<=176:continue
            payload=self.exact(size,until)
            if payload[0]==1:raise RuntimeError('Nodo rechazo la solicitud: '+payload.hex())
            if payload[0] in wanted:return payload
        raise TimeoutError('Sin respuesta esperada')
    def identify(self):
        for attempt in range(4):
            try:
                result=self.request(bytes([22,3]),{13})
                if len(result)<80:raise ValueError('DEVICE_INFO incompleto')
                print('Firmware:',result[60:80].split(b'\0')[0].decode(errors='replace'))
                self.request(bytes([1])+bytes(7)+b'BlastMeshConsole',{5})
                return
            except TimeoutError:
                if attempt==3:raise
                self.port.reset_input_buffer()
    def command(self,text):
        if text.startswith('channel hashtag '):
            parts=text.split()
            if len(parts)!=4:raise ValueError('Uso: channel hashtag INDICE NOMBRE')
            idx=int(parts[2]);tag='#'+parts[3].lstrip('#');name=tag[1:].encode()
            if not 0<=idx<8 or not 1<=len(name)<=31:raise ValueError('Indice 0..7, nombre 1..31 bytes')
            key=hashlib.sha256(tag.encode()).digest()[:16]
            self.request(bytes([32,idx])+name.ljust(32,b'\0')+key,{0})
            print('Canal guardado');return
        data=text.encode()
        if not 2<=len(data)<=158 or any(c in data for c in (b'\0',b'\r',b'\n')):raise ValueError('Una linea de 2..158 bytes')
        result=self.request(bytes([66])+data,{29})[1:].decode(errors='replace')
        if text.startswith(('password ','set wifi.pwd ')):
            print('Respuesta recibida; contenido oculto por contener credenciales')
        else:print(result)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port',default='/dev/ttyUSB0')
    parser.add_argument('--command')
    args=parser.parse_args();console=None
    try:
        console=Console(args.port);console.identify()
        if args.command:console.command(args.command);return
        print('Consola local. salir para terminar; no guarda historial.')
        while True:
            try:line=input('BlastMesh> ').strip()
            except EOFError:break
            if line in ('salir','exit'):break
            if line:
                console.command(line)
                if line=='reboot':break
    except (OSError,TimeoutError,ValueError,RuntimeError) as exc:
        raise SystemExit(str(exc))
    finally:
        if console:console.close()
if __name__=='__main__':main()
