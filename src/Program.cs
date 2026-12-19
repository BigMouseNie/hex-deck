using System;
using System.Windows;

namespace HexDeck
{
    internal static class Program
    {
        [STAThread]
        static int Main(string[] args)
        {
            uint initial = 0;
            if (args.Length == 1)
                BitOperations.TryParse(args[0], false, out initial);
            var app = new Application();
            return app.Run(new MainWindow(initial));
        }
    }
}
