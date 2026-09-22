use strict;
use warnings;

{
    my $n = 0;
    sub cd {
        $n++;
        print "count: $n\n";
    }

   my $str = "hoge";
   sub callback {
       sub {
           return $str;
       }
   }
}


cd();
cd();
cd();


print callback->() . "\n";
