set -eu
awk '/^sun /{if(($3>0)!=on){print "edge",$2,$3;on=($3>0)};if($2>19300&&$3>p){p=$3;j=$2}}END{print "peak",j,p}' build/gate
