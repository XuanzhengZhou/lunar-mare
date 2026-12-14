import json,sys
from math import cos,sin,radians
stars=json.load(open(sys.argv[1]))["features"]
with open("src/stars.inc","w") as out:
 for star in stars:
  ra,dec=map(radians,star['geometry']['coordinates'])
  p=star['properties']
  eps=radians(23.439)
  x,y,z=cos(ra)*cos(dec),sin(ra)*cos(dec),sin(dec)
  y,z=y*cos(eps)+z*sin(eps),z*cos(eps)-y*sin(eps)
  lon=radians(101)
  along=x*sin(lon)-y*cos(lon)
  front=x*cos(lon)+y*sin(lon)
  print('{%.9f,%.9f,%.9f,%.3f,%.3f},'%(.573576*along-.819152*z,.819152*along+.573576*z,front,p['mag'],float(p['bv'] or .5)),file=out)
print(len(stars))
