import concurrent.futures,gzip,os,socket,subprocess,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
  cls.p=subprocess.Popen([str(ROOT/'build/server'),'0'],stdout=subprocess.PIPE,text=True);cls.port=int(cls.p.stdout.readline().split()[1])
 @classmethod
 def tearDownClass(cls):cls.p.terminate();cls.p.wait();cls.p.stdout.close()
 def connect(self):return socket.create_connection(('127.0.0.1',self.port),timeout=3)
 def response(self,f,head=False):
  status=f.readline();self.assertTrue(status.startswith(b'HTTP/1.1 '),status);headers={}
  while (line:=f.readline())!=b'\r\n':
   self.assertTrue(line);key,value=line.split(b':',1);headers[key.lower()]=value.strip()
  return int(status.split()[1]),headers,b'' if head else f.read(int(headers[b'content-length']))
 def test_fragmented_binary_echo_and_pipeline_keepalive(self):
  with self.connect() as s:
   f=s.makefile('rb');body=b'abc\0def\r\n'*100
   raw=b'POST /echo HTTP/1.1\r\nHost: local\r\nContent-Length: '+str(len(body)).encode()+b'\r\n\r\n'+body+b'GET / HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n'
   for i in range(0,len(raw),7):s.sendall(raw[i:i+7])
   self.assertEqual(self.response(f)[2],body);self.assertEqual(self.response(f)[0],200);self.assertEqual(f.read(),b'');f.close()
 def test_gzip_interoperability_and_actual_compression(self):
  for body in [b'',b'A',b'abcd'*16000,bytes(range(256))*200,os.urandom(65536)]:
   with self.connect() as s:
    s.sendall(b'POST /echo HTTP/1.1\r\nHost: x\r\nAccept-Encoding: gzip\r\nConnection: close\r\nContent-Length: '+str(len(body)).encode()+b'\r\n\r\n'+body)
    with s.makefile('rb') as f:code,h,data=self.response(f)
    self.assertEqual(code,200);self.assertEqual(h[b'content-encoding'],b'gzip');self.assertEqual(gzip.decompress(data),body)
    if len(body)==64000:self.assertLess(len(data),len(body)//10)
 def test_head_followed_by_get(self):
  with self.connect() as s:
   s.sendall(b'HEAD / HTTP/1.1\r\nHost: x\r\n\r\nGET / HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n')
   with s.makefile('rb') as f:self.assertEqual(self.response(f,True)[0],200);self.assertEqual(self.response(f)[2],b'raw tcp http server\n')
 def test_reject_ambiguous_frames(self):
  for port in ['invalid','-1','65536','999999999999999999999999']:
   self.assertEqual(subprocess.run([str(ROOT/'build/server'),port],capture_output=True).returncode,2)
  for headers in [b'Host: x\r\nContent-Length: 1\r\nContent-Length: 1',b'Host: x\r\nHost: y',b'Host : x',b'X: y',b'Host: x\r\nContent-Length: -1',b'Host: x\r\nContent-Length: 65537',b'Host: x\r\nTransfer-Encoding: chunked']:
   with self.connect() as s:
    s.sendall(b'POST /echo HTTP/1.1\r\n'+headers+b'\r\n\r\n')
    with s.makefile('rb') as f:self.assertIn(self.response(f)[0],[400,413,501]);self.assertEqual(f.read(),b'')
 def test_concurrent_clients(self):
  def request(i):
   with self.connect() as s:
    s.sendall(b'GET / HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n')
    with s.makefile('rb') as f:return self.response(f)[0]
  with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:self.assertEqual(list(pool.map(request,range(64))),[200]*64)
