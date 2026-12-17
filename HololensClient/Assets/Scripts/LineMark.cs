using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class LineMark : MonoBehaviour
{
    public bool enable_continuous;
    public GameObject run;
    public LineRenderer line;

    private int i;
    private bool start_flag;
    private bool clean_flag;

    Vector3 RunStart;
    Vector3 RunNext;


    // Start is called before the first frame update
    void Start()
    {
        RunStart = run.transform.position;
        line.startWidth = 0.005f;
        line.endWidth = 0.005f;
        i = 0;
        start_flag = false;
        clean_flag = false;
    }

    // Update is called once per frame
    void Update()
    {
        if (enable_continuous)
        {
            if (run.activeSelf && start_flag)
            {
                RunNext = run.transform.position;
                if (Vector3.Distance(RunStart, RunNext) > 1e-5)
                {

                    line.positionCount = i + 1;// set point number
                    line.SetPosition(i, run.transform.position);
                    i++;

                }
                RunStart = RunNext;
            }
            else if (!run.activeSelf)
            {
                CleanMark();
            }
        }
    }

    public void CleanMark()
    {
        if (line.positionCount != 0)
        {
            i = 0;
            line.positionCount = 0;
            start_flag = false;
            clean_flag = true;
        }
    }

    public void StartMark()
    {
        if (run.activeSelf)
        {
            clean_flag = false;
            if (enable_continuous)
            {
                if (start_flag == true)
                {
                    start_flag = false;
                }
                else
                {
                    start_flag = true;
                    RunStart = run.transform.position;
                }
            }
            else
            {
                start_flag = true;
                RunNext = run.transform.position;
                line.positionCount = line.positionCount + 1;// set point number
                line.SetPosition(line.positionCount - 1, run.transform.position);
            }
        }
        else
        {
            if (start_flag == true)
            {
                start_flag = false;
            }
            if (clean_flag == true)
            {
                clean_flag = false;
            }
        }
    }

    public bool IsClean()
    {
        return clean_flag;
    }

     public bool IsTracking()
     {
        if (enable_continuous)
            return start_flag;
        else
        {
            if (start_flag)
            {
                start_flag = false;
                return true;
            }
            else
                return false;
        }
    }
}
