package Demo::Accessors; # Constructor adapted 2026-10-11 from Class::Accessor::Lite 0.08, Kazuho Oku (2008-2010), Perl terms.
# https://fastapi.metacpan.org/v1/source/KAZUHO/Class-Accessor-Lite-0.08/lib/Class/Accessor/Lite.pm
sub constructor {
    return sub {
        my $class = shift;
        return bless { (@_ == 1 && ref($_[0]) eq 'HASH' ? %{$_[0]} : @_) }, $class;
    };
}

sub accessor {
    my ($field, $mode) = @_;
    return sub {
        if (@_ == 1) {
            die "write-only accessor\n" if $mode eq 'wo';
            return $_[0]->{$field};
        }
        die "read-only accessor\n" if $mode eq 'ro';
        return $_[0]->{$field} = $_[1] if @_ == 2;
        shift->{$field} = \@_;
    };
}

sub install {
    my ($package, $mode, @fields) = @_;
    for my $field (@fields) {
        *{$package . '::' . $field} = accessor($field, $mode);
    }
}

sub import {
    shift;
    my $package = caller(0);
    my %options = @_;
    for my $mode (qw(rw ro wo)) {
        if (defined $options{$mode}) {
            die "accessor names must be an array reference\n" unless ref($options{$mode}) eq 'ARRAY';
            install($package, $mode, @{$options{$mode}});
        }
    }
    *{$package . '::new'} = constructor() if $options{new};
}

1;
