int x;
x = 1;
{
    int x;
    x = 2;
    {
        int y;
        y = x + 1;
        print y;
    }
    print x;
}
print x;
