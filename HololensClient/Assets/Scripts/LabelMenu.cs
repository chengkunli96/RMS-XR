using System.Collections;
using System.Collections.Generic;
using TMPro;
using UnityEngine;

public class LabelMenu : MonoBehaviour
{
    public Transform lable_menu;
    public LineRenderer hinge_line;
    public TextMeshPro label_txt;
    private bool blabel;
    private Transform grandparent;
    private Vector3 init_scale;
    // Start is called before the first frame update

    void Start()
    {
        hinge_line.startWidth = 0.005f;
        hinge_line.endWidth = 0.005f;

        init_scale = lable_menu.localScale;
        grandparent = this.transform.parent.parent;
        lable_menu.gameObject.SetActive(false);
        hinge_line.gameObject.SetActive(false);
        blabel = false;
    }

    // Update is called once per frame
    void Update()
    {
        //Debug.Log(this.transform.position);
        hinge_line.SetPosition(0, this.transform.position);
        hinge_line.SetPosition(1, lable_menu.position + new Vector3(-0.04f, 0, 0));
        lable_menu.localScale = init_scale / grandparent.localScale.x;
        lable_menu.eulerAngles = new Vector3(0, lable_menu.eulerAngles.y, 0);

    }

    public void EnableLabel()
    {
        if (lable_menu.gameObject.activeSelf == false)
        {
            lable_menu.gameObject.SetActive(true);
            hinge_line.gameObject.SetActive(true);
            blabel = true;
        }
    }

    public void DisableLabel()
    {
        if (lable_menu.gameObject.activeSelf == true)
        {
            lable_menu.gameObject.SetActive(false);
            hinge_line.gameObject.SetActive(false);
            blabel = false;

        }
    }

    public string GetLabelText()
    {
        return label_txt.text;
    }

    public bool LabelAvailable()
    {
        return blabel;
    }

    public void SetLabelText(string txt)
    {
        label_txt.text = txt;
    }
}
