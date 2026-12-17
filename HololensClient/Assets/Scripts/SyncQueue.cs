using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Runtime.InteropServices;
using System.Threading;



namespace Assets
{
    class SyncQueue<T>
    {
        private Queue<T> queue;
        private int queue_size;
        public SyncQueue(int size)
        {
            queue = new Queue<T>(size);
            queue_size = size;
        }

        public T Dequeue()
        {
            T Result = default(T);
            lock (this)
            {
                while (queue.Count == 0)
                    Monitor.Wait(this);
                Result = queue.Dequeue();
                Monitor.Pulse(this);
            }
            return Result;
        }

        public void Enqueue(T Data)
        {
            lock (this)
            {
                while (queue.Count >= queue_size)
                {
                    var Result = queue.Dequeue();
                }
                queue.Enqueue(Data);
                Monitor.Pulse(this);
            }
        }

        public int Count()
        {
            int num = 0;
            lock (this)
            {
                num = queue.Count;
            }
            return num;
        }

    }
}
