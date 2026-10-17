export const cases=[
 ['replace','package A;sub DESTROY{print "D"}package main;my $x=bless {},"A";print "B";$x=undef;print "E";'],
 ['scope','package A;sub DESTROY{print "D"}package main;print "B";{my $x=bless {},"A";print "I"}print "E";'],
 ['shared','package A;sub DESTROY{print "D"}package main;my $x=bless {},"A";my $y=$x;$x=undef;print "B";$y=undef;print "E";'],
 ['absent','package A;package main;my $x=bless {},"A";$x=undef;print 7;'],
 ['throw','package A;sub DESTROY{print "D";die "oops\\n"}package main;$@="old";my $x=bless {},"A";$x=undef;print "[$@]";'],
 ['context','package A;sub DESTROY{print defined(wantarray)?"bad":"void";print ":",ref($_[0]),":",scalar caller}package main;my $x=bless {},"A";$x=undef;'],
 ['nested','package B;sub DESTROY{print "B"}package A;sub DESTROY{my $b=bless {},"B";print "A";$b=undef;print "a"}package main;my $x=bless {},"A";$x=undef;print "E";'],
 ['resurrection','package A;sub DESTROY{print "D";$main::saved=$_[0] if $main::count++==0}package main;my $x=bless {},"A";$x=undef;print ref($saved);my $y=$saved;$saved=undef;$y=undef;print "E";'],
 ['rebless','package B;sub DESTROY{print "B"}package A;sub DESTROY{print "A";bless $_[0],"B"}package main;my $x=bless {},"A";$x=undef;print "E";'],
 ['same-bless','package A;sub DESTROY{print "A";bless $_[0],"A"}package main;my $x=bless {},"A";$x=undef;print "E";'],
 ['inherited','package A;sub DESTROY{print "D"}package B;our @ISA=("A");package main;my $x=bless {},"B";$x=undef;'],
 ['autoload','package A;sub AUTOLOAD{print $AUTOLOAD}package main;my $x=bless {},"A";$x=undef;'],
 ['readonly','package A;sub DESTROY{eval{$_[0]=undef};print $@}package main;my $x=bless {},"A";$x=undef;'],
 ['error-change','package A;sub DESTROY{$@="new";die "oops\\n"}package main;$@="old";my $x=bless {},"A";$x=undef;print "[$@]";'],
];

cases.push(
 ['global','package A;sub DESTROY{print "D"}package main;our $x=bless {},"A";print "E";'],
 ['global-end','package A;sub DESTROY{print "D"}package main;our $x=bless {},"A";END{print "N"}print "E";'],
 ['global-cycle','package A;sub DESTROY{print "D"}package main;our $x=bless {},"A";$x->{self}=$x;print "E";'],
 ['local','package A;sub DESTROY{print $_[0]->{n}}package main;our $x=bless {n=>1},"A";{local $x=bless {n=>2},"A";print "B"}print "E";$x=undef;'],
 ['unwind','package A;sub DESTROY{print "D"}package main;eval{my $x=bless {},"A";die "oops\n"};print $@;'],
 ['array','package A;sub DESTROY{print "D"}package main;my @a=(bless({},"A"));@a=();print "E";'],
 ['hash','package A;sub DESTROY{print "D"}package main;my %a=(x=>bless({},"A"));delete $a{x};print "E";'],
);
cases.push(
 ['data','package A;sub DESTROY{print ref($_[0]),":",$_[0]->{n};$_[0]->{n}++;print ":",$_[0]->{n}}package main;my $x=bless {n=>7},"A";$x=undef;print "E";'],
 ['array-data','package A;sub DESTROY{print $_[0]->[0];$_[0]->[0]++;print $_[0]->[0]}package main;my $x=bless [7],"A";$x=undef;print "E";'],
 ['closure-owner','package A;sub DESTROY{print "D"}package main;my $c;{my $x=bless {},"A";$c=sub{$x}}print "B";$c=undef;print "E";'],
 ['read-then-write','sub f{eval{$_[0]=7};print $@}f(3);'],
 ['error-inner-eval','package A;sub DESTROY{eval{die "new\n"}}package main;$@="old";my $x=bless {},"A";$x=undef;print "[$@]";']
);
cases.push(
 ['global-resurrection','package A;sub DESTROY{$main::saved=$_[0]}package main;our $x=bless {},"A";print "E";'],
 ['die-hook','package A;sub DESTROY{die "oops\n"}package main;$SIG{__DIE__}=sub{print "hook:",$_[0]};{my $x=bless {},"A"}print "E";'],
 ['throw-object','package E;sub DESTROY{print "X"}package A;sub DESTROY{die bless {},"E"}package main;{my $x=bless {},"A"}print "E";'],
 ['delete-referent','package A;sub DESTROY{delete $_[0]->{n};print scalar keys %{$_[0]}}package main;{my $x=bless {n=>7},"A"}print "E";'],
 ['caller-detail','package A;sub DESTROY{my @c=caller(0);print $c[0],":",$c[3],":",$c[5]}package main;{my $x=bless {},"A"}print "E";']
);
