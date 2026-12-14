constexpr int rays=512;
struct Aperture{ float x,top,bottom; };
static Aperture ray[rays];
static double contactRidge(const Frame& c){
 double contact=1;
 double x=CX+c.x,z=CZ+c.z;
 #pragma omp parallel for num_threads(24) reduction(min:contact)
 for(int k=0;k<rays;k++){
  double dx=ALPHA*((2.*k+1)/rays-1),rad=sqrt(ALPHA*ALPHA-dx*dx);
  double slope=-1;
  for(int j=int(z)+1;j<H;j++){
    double distance=j-z,xx=x+dx*distance;
    int l=int(xx);
    double hh=at(l,j).y+(xx-l)*(at(l+1,j).y-at(l,j).y);
    slope=max(slope,(hh-c.y)/distance);
  }
  for(int j=H/horizon::step;j<horizon::nz;j++){
    double distance=j*horizon::step-z;
    slope=max(slope,(horizon::sample(c.x+dx*distance,j)-c.y)/distance);
  }
  ray[k]={float(dx),float(rad),float(slope)};
  contact=min(contact,slope-rad);
 }
 return contact;
}
